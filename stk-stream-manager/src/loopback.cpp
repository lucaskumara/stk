#include "loopback.hpp"

#include <QDesktopServices>
#include <QHostAddress>
#include <QRandomGenerator>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

#include "oauth.hpp"

namespace {

constexpr int SIGN_IN_TIMEOUT_MS = 5 * 60 * 1000;
// The browser's request line and headers; anything bigger isn't a browser coming back.
constexpr qint64 MAX_REQUEST_BYTES = 16 * 1024;

QString randomText(int length)
{
	static const char CHARS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-._~";
	QString text;
	for (int i = 0; i < length; ++i)
		text += QLatin1Char(CHARS[QRandomGenerator::system()->bounded(int(sizeof(CHARS) - 1))]);
	return text;
}

QByteArray page(const char *status, const QString &message)
{
	const QByteArray body = QByteArray("<!doctype html><meta charset=utf-8><title>STK Stream Manager</title>"
					   "<body style=\"font:15px system-ui;background:#141415;color:#ebe8e3;"
					   "padding:40px\">") +
				message.toUtf8() + "</body>";
	return QByteArray("HTTP/1.1 ") + status + "\r\nContent-Type: text/html; charset=utf-8\r\nContent-Length: " +
	       QByteArray::number(body.size()) + "\r\nConnection: close\r\n\r\n" + body;
}

} // namespace

Loopback::Loopback(const QString &platform, quint16 port, QObject *parent)
	: QObject(parent),
	  platform_(platform),
	  port_(port),
	  timeout_(new QTimer(this))
{
	timeout_->setSingleShot(true);
	connect(timeout_, &QTimer::timeout, this, [this] {
		cancel();
		emit failed(QStringLiteral("%1 sign-in timed out. Connect again.").arg(platform_));
	});
}

void Loopback::begin(const MakeUrl &makeUrl)
{
	cancel();
	// Both, because the browser may resolve localhost to either.
	for (const QHostAddress &address : {QHostAddress(QHostAddress::LocalHost), QHostAddress(QHostAddress::LocalHostIPv6)}) {
		auto *server = new QTcpServer(this);
		if (server->listen(address, port_)) {
			connect(server, &QTcpServer::newConnection, this, [this, server] { onConnection(server); });
			servers_.append(server);
		} else {
			delete server;
		}
	}
	if (servers_.isEmpty()) {
		emit failed(QStringLiteral("Port %1 is in use, so %2 can't hand the sign-in back. Close what's using "
					   "it and try again.")
				    .arg(port_)
				    .arg(platform_));
		return;
	}
	verifier_ = randomText(64);
	state_ = randomText(32);
	timeout_->start(SIGN_IN_TIMEOUT_MS);
	QDesktopServices::openUrl(makeUrl(OAuth::challenge(verifier_), state_));
}

void Loopback::cancel()
{
	timeout_->stop();
	for (QTcpServer *server : servers_)
		server->deleteLater();
	servers_.clear();
}

void Loopback::onConnection(QTcpServer *server)
{
	while (QTcpSocket *socket = server->nextPendingConnection()) {
		// Owned here, not by the server, so the reply still gets out after the server is closed.
		socket->setParent(this);
		connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
		connect(socket, &QTcpSocket::readyRead, this, [this, socket] {
			if (socket->bytesAvailable() > MAX_REQUEST_BYTES) {
				socket->abort();
				return;
			}
			if (!socket->canReadLine())
				return;
			const QByteArray line = socket->readLine(MAX_REQUEST_BYTES);
			const OAuth::Callback callback = OAuth::parseRequestLine(line);
			if (!callback.isCallback) {
				socket->write(page("404 Not Found", QStringLiteral("Not found.")));
				socket->disconnectFromHost();
				return;
			}
			const bool ok = !callback.code.isEmpty() && callback.state == state_ && !servers_.isEmpty();
			socket->write(page("200 OK",
					   ok ? QStringLiteral("Signed in to %1. You can close this tab and go back to OBS.")
							.arg(platform_)
					      : QStringLiteral("%1 sign-in didn't finish. Go back to OBS and try again.")
							.arg(platform_)));
			socket->disconnectFromHost();
			onCallback(line);
		});
	}
}

void Loopback::onCallback(const QByteArray &requestLine)
{
	if (servers_.isEmpty())
		return; // already handled, or cancelled
	const OAuth::Callback callback = OAuth::parseRequestLine(requestLine);
	cancel();
	// The state must be the one this sign-in sent, so another page can't push a code in.
	if (callback.code.isEmpty() || callback.state != state_) {
		emit failed(callback.error == QLatin1String("access_denied")
				    ? QStringLiteral("%1 sign-in was declined. Connect again to retry.").arg(platform_)
				    : QStringLiteral("%1 sign-in didn't finish. Connect again.").arg(platform_));
		return;
	}
	emit codeReceived(callback.code, verifier_);
}
