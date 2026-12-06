#pragma once

#include <functional>

#include <QByteArray>
#include <QList>
#include <QObject>
#include <QString>
#include <QUrl>

class QTcpServer;
class QTimer;

// The browser half of an OAuth sign-in with PKCE: opens the platform's sign-in page and listens on
// localhost for the browser to come back with a code. Kick and YouTube each own one. Runs on the Qt
// thread; trading the code for tokens is up to the owner.
class Loopback : public QObject {
	Q_OBJECT

public:
	// Builds the sign-in page's URL from the PKCE challenge and the state.
	using MakeUrl = std::function<QUrl(const QString &challenge, const QString &state)>;

	Loopback(const QString &platform, quint16 port, QObject *parent);

	// Emits failed at once when the port is taken.
	void begin(const MakeUrl &makeUrl);
	// Stops waiting for the browser. Emits nothing.
	void cancel();

signals:
	// verifier is this sign-in's PKCE verifier, needed with the code to get tokens.
	void codeReceived(const QString &code, const QString &verifier);
	void failed(const QString &message);

private:
	void onConnection(QTcpServer *server);
	void onCallback(const QByteArray &requestLine);

	QString platform_;
	quint16 port_;
	QList<QTcpServer *> servers_;
	QTimer *timeout_;
	QString verifier_;
	QString state_;
};
