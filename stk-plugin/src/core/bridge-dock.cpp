#include "bridge-dock.hpp"

#include <QFileInfo>
#include <QJsonDocument>
#include <QLabel>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <obs-module.h>
#include <plugin-support.h>

#include "third-party/browser-panel.hpp"

namespace {

constexpr int BROWSER_INIT_POLL_MS = 50;
constexpr const char *TITLE_PREFIX = "stk:";
// The longest real command is Multistream's save with a key and URL at their limits, well under this.
constexpr int MAX_COMMAND_LENGTH = 8 * 1024;

std::string pageUrlString(const QString &file)
{
	return QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded).toStdString();
}

} // namespace

BridgeDock::BridgeDock(const char *page, const char *name, QWidget *parent) : QWidget(parent)
{
	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	if (!createPage(page)) {
		auto *notice = new QLabel(
			QStringLiteral("%1 needs OBS's browser support (obs-browser), which isn't available in this copy of OBS.")
				.arg(QString::fromUtf8(name)),
			this);
		notice->setWordWrap(true);
		notice->setMargin(12);
		layout->addWidget(notice);
	}
}

bool BridgeDock::createPage(const char *page)
{
	// Kept for the life of OBS, as OBS keeps its own: the browser widgets come from it.
	static QCef *cef = obs_browser_init_panel();
	if (!cef)
		return false;
	cef_ = cef;

	char *path = obs_module_file(page);
	if (!path) {
		obs_log(LOG_WARNING, "The dock page (data/%s) is missing from the plugin", page);
		return false;
	}
	// Always the bundled page on disk: it is never loaded from the network.
	pageFile_ = QString::fromUtf8(path);
	bfree(path);

	// Safe to call more than once. Browser start-up finishes in the background; waiting for it here
	// could block the UI thread CEF itself needs on some platforms, so check back until it's ready.
	cef_->init_browser();
	auto *waitTimer = new QTimer(this);
	connect(waitTimer, &QTimer::timeout, this, [this, waitTimer] {
		if (!cef_->initialized())
			return;
		waitTimer->deleteLater();

		page_ = cef_->create_widget(this, pageUrlString(pageFile_), nullptr);
		if (!page_) {
			obs_log(LOG_WARNING, "Could not create the dock's browser panel");
			return;
		}
		// String-based connections: QCefWidget's meta-object lives in obs-browser, not in this plugin.
		connect(page_, SIGNAL(titleChanged(QString)), this, SLOT(onPageTitle(QString)));
		connect(page_, SIGNAL(urlChanged(QString)), this, SLOT(onPageUrl(QString)));
		layout()->addWidget(page_);
		pageCreated();
	});
	waitTimer->start(BROWSER_INIT_POLL_MS);
	return true;
}

void BridgeDock::onPageUrl(const QString &url)
{
	// The page has no links of its own, so anywhere else got there by accident: go back. CEF reports
	// the address percent-encoded, so compare files, not strings.
	const QUrl current(url);
	if (current.isEmpty() || current.scheme() == QLatin1String("about"))
		return;
	if (current.isLocalFile() && QFileInfo(current.toLocalFile()) == QFileInfo(pageFile_))
		return;
	pageReady_ = false;
	page_->setURL(pageUrlString(pageFile_));
}

void BridgeDock::sendToPage(const QJsonObject &message)
{
	if (!page_)
		return;
	const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
	page_->executeJavaScript("window.stkReceive && window.stkReceive(" + json.toStdString() + ");");
}

void BridgeDock::sendState(const QJsonObject &state)
{
	if (pageReady_)
		sendToPage(QJsonObject{{"type", "state"}, {"state", state}});
}

void BridgeDock::onPageTitle(const QString &title)
{
	// Only the page's own commands; its plain title and anything malformed are ignored. Titles are never
	// logged: a save command can carry a stream key.
	if (!title.startsWith(QLatin1String(TITLE_PREFIX)) || title.size() > MAX_COMMAND_LENGTH)
		return;

	const QJsonObject command =
		QJsonDocument::fromJson(title.mid(QLatin1String(TITLE_PREFIX).size()).toUtf8()).object();
	const QJsonValue seq = command.value("seq");
	if (!seq.isDouble())
		return;

	QString problem;
	if (command.value("type").toString() == QLatin1String("ready"))
		pageReady_ = true;
	else
		problem = handleCommand(command);

	QJsonObject ack{{"type", "ack"}, {"seq", seq}};
	if (!problem.isEmpty())
		ack.insert("error", problem);
	sendToPage(ack);
	afterCommand();
	pushState();
}
