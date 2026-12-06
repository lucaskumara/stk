#include "manager-dock.hpp"

#include <QDesktopServices>
#include <QFileInfo>
#include <cstring>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <obs-module.h>
#include <plugin-support.h>

#include "manager-fields.hpp"
#include "manager-platforms.hpp"
#include "third-party/browser-panel.hpp"

namespace {

constexpr int BROWSER_INIT_POLL_MS = 50;
constexpr const char *TITLE_PREFIX = "stk:";
constexpr int MAX_COMMAND_LENGTH = 4 * 1024;

QString platformName(const char *id)
{
	for (const Platform &platform : PLATFORMS)
		if (std::strcmp(platform.id, id) == 0)
			return QString::fromUtf8(platform.name);
	return QString::fromUtf8(id);
}

std::string urlString(const QString &file)
{
	return QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded).toStdString();
}

} // namespace

template<class S>
void ManagerDock::wire(S &service, SettingsStore::Account &account, Progress &progress)
{
	connect(&service, &S::signedIn, this, [this, &account, &progress](const SettingsStore::Account &signedIn) {
		account = signedIn;
		SettingsStore::saveAccounts(accounts_);
		setResult(progress, QStringLiteral("idle"), {});
	});
	connect(&service, &S::signInFailed, this, [this, &progress](const QString &message) {
		setResult(progress, QStringLiteral("failed"), message);
	});
	connect(&service, &S::synced, this, [this, &account, &progress](const QString &refreshToken) {
		// Refresh tokens may work only once: the newest one must be saved or the sign-in is lost.
		if (!refreshToken.isEmpty())
			account.refreshToken = refreshToken;
		SettingsStore::saveAccounts(accounts_);
		setResult(progress, QStringLiteral("synced"), {});
	});
	connect(&service, &S::syncFailed, this,
		[this, &account, &progress](const QString &message, const QString &refreshToken, bool signedOut) {
			if (signedOut)
				account = {};
			else if (!refreshToken.isEmpty())
				account.refreshToken = refreshToken;
			SettingsStore::saveAccounts(accounts_);
			setResult(progress, QStringLiteral("failed"), message);
		});
}

ManagerDock::ManagerDock(QWidget *parent)
	: QWidget(parent),
	  info_(SettingsStore::load()),
	  accounts_(SettingsStore::loadAccounts())
{
	// In PLATFORMS order. sync reads the stream info when it runs, not now.
	services_ = {
		{QStringLiteral("twitch"), &accounts_.twitch, &twitchProgress_, &twitch_, true, [this] { twitch_.signIn(); },
		 [this] { twitch_.cancel(); }, [this] { twitch_.sync(accounts_.twitch, info_.title, info_.category); }},
		{QStringLiteral("youtube"), &accounts_.youtube, &youtubeProgress_, &youtube_, YouTube::available(),
		 [this] { youtube_.signIn(); }, [this] { youtube_.cancel(); },
		 [this] {
			 const bool withDescription = info_.added.contains(QStringLiteral("description"));
			 youtube_.sync(accounts_.youtube, info_.title,
				       withDescription ? std::optional(info_.description) : std::nullopt);
		 }},
		{QStringLiteral("kick"), &accounts_.kick, &kickProgress_, &kick_, Kick::available(), [this] { kick_.signIn(); },
		 [this] { kick_.cancel(); }, [this] { kick_.sync(accounts_.kick, info_.title, info_.category); }},
	};
	wire(twitch_, accounts_.twitch, twitchProgress_);
	wire(youtube_, accounts_.youtube, youtubeProgress_);
	wire(kick_, accounts_.kick, kickProgress_);
	connect(&twitch_, &Twitch::codeReady, this, [this](const QString &code, const QString &uri) {
		twitchProgress_.code = code;
		QDesktopServices::openUrl(QUrl(uri));
		pushState();
	});

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	if (!createPage()) {
		auto *notice = new QLabel(QStringLiteral("STK Stream Manager needs OBS's browser support (obs-browser), "
							 "which isn't available in this copy of OBS."),
					  this);
		notice->setWordWrap(true);
		notice->setMargin(12);
		layout->addWidget(notice);
	}
}

ManagerDock::~ManagerDock() = default;

bool ManagerDock::createPage()
{
	// Kept for the life of OBS, as OBS keeps its own: the browser widgets come from it.
	static QCef *cef = obs_browser_init_panel();
	if (!cef)
		return false;
	cef_ = cef;

	char *path = obs_module_file("dock/index.html");
	if (!path) {
		obs_log(LOG_WARNING, "The dock page (data/dock/index.html) is missing from the plugin");
		return false;
	}
	pageFile_ = QString::fromUtf8(path);
	bfree(path);

	cef->init_browser();
	auto *waitTimer = new QTimer(this);
	connect(waitTimer, &QTimer::timeout, this, [this, waitTimer] {
		if (!cef_->initialized())
			return;
		waitTimer->deleteLater();

		page_ = cef_->create_widget(this, urlString(pageFile_), nullptr);
		if (!page_) {
			obs_log(LOG_WARNING, "Could not create the dock's browser panel");
			return;
		}
		// String-based connections: QCefWidget's meta-object lives in obs-browser, not in this plugin.
		connect(page_, SIGNAL(titleChanged(QString)), this, SLOT(onPageTitle(QString)));
		connect(page_, SIGNAL(urlChanged(QString)), this, SLOT(onPageUrl(QString)));
		layout()->addWidget(page_);
	});
	waitTimer->start(BROWSER_INIT_POLL_MS);
	return true;
}

void ManagerDock::onPageUrl(const QString &url)
{
	// The page has no links of its own, so anywhere else got there by accident: go back.
	const QUrl current(url);
	if (current.isEmpty() || current.scheme() == QLatin1String("about"))
		return;
	if (current.isLocalFile() && QFileInfo(current.toLocalFile()) == QFileInfo(pageFile_))
		return;
	pageReady_ = false;
	page_->setURL(urlString(pageFile_));
}

void ManagerDock::sendToPage(const QJsonObject &message)
{
	if (!page_)
		return;
	const QByteArray json = QJsonDocument(message).toJson(QJsonDocument::Compact);
	page_->executeJavaScript("window.stkReceive && window.stkReceive(" + json.toStdString() + ");");
}

void ManagerDock::onPageTitle(const QString &title)
{
	if (!title.startsWith(QLatin1String(TITLE_PREFIX)) || title.size() > MAX_COMMAND_LENGTH)
		return;

	const QJsonObject command =
		QJsonDocument::fromJson(title.mid(QLatin1String(TITLE_PREFIX).size()).toUtf8()).object();
	const QJsonValue seq = command.value("seq");
	if (!seq.isDouble())
		return;

	const QString problem = handleCommand(command);
	QJsonObject ack{{"type", "ack"}, {"seq", seq}};
	if (!problem.isEmpty())
		ack.insert("error", problem);
	sendToPage(ack);
	pushState();
}


void ManagerDock::setResult(Progress &progress, const QString &sync, const QString &error)
{
	progress.code.clear();
	progress.waiting = false;
	progress.sync = sync;
	progress.error = error;
	pushState();
}

const ManagerDock::Service *ManagerDock::service(const QString &platformId) const
{
	for (const Service &s : services_)
		if (s.id == platformId)
			return &s;
	return nullptr;
}

bool ManagerDock::isConnected(const QString &platformId) const
{
	const Service *s = service(platformId);
	return s && s->account->connected();
}

void ManagerDock::pushState()
{
	if (!pageReady_)
		return;

	QJsonArray platforms;
	for (const Platform &platform : PLATFORMS) {
		const QString id = QString::fromUtf8(platform.id);
		QJsonObject entry{{"id", id}, {"name", platform.name}, {"connected", isConnected(id)}, {"sync", "idle"}};
		const Service *s = service(id);
		if (s && s->account->connected())
			entry.insert("account", s->account->login);
		if (s) {
			const Progress *progress = s->progress;
			entry.insert("sync", progress->sync);
			if (!progress->code.isEmpty())
				entry.insert("code", progress->code);
			if (progress->waiting)
				entry.insert("waiting", true);
			if (!progress->error.isEmpty())
				entry.insert("error", progress->error);
		}
		platforms.append(entry);
	}
	const QJsonObject state{{"title", info_.title},
				{"category", info_.category},
				{"description", info_.description},
				{"added", QJsonArray::fromStringList(info_.added)},
				{"platforms", platforms}};
	sendToPage(QJsonObject{{"type", "state"}, {"state", state}});
}

QString ManagerDock::connectPlatform(const QString &id)
{
	const Service *s = service(id);
	if (!s)
		return QStringLiteral("Unknown platform.");
	if (s->account->connected())
		return {};
	const QString name = platformName(s->id.toUtf8().constData());
	if (!s->available)
		return QStringLiteral("This build has no %1 client secret, so it can't sign in to %1.").arg(name);
	if (s->worker->busy())
		return QStringLiteral("%1 is still working. Try again in a moment.").arg(name);
	*s->progress = {};
	s->progress->waiting = true;
	s->signIn();
	return {};
}

QString ManagerDock::cancelConnect(const QString &id)
{
	const Service *s = service(id);
	if (s && s->progress->waiting) {
		s->cancel();
		setResult(*s->progress, QStringLiteral("idle"), {});
	}
	return {};
}

QString ManagerDock::disconnectPlatform(const QString &id)
{
	const Service *s = service(id);
	if (!s)
		return QStringLiteral("Unknown platform.");
	if (s->worker->busy())
		return QStringLiteral("Still working. Try again in a moment.");
	// shortcut: forgets the sign-in here without revoking it at the platform; the user can revoke it in
	// their account's connected apps. Add revoking if users ask for it.
	*s->account = {};
	SettingsStore::saveAccounts(accounts_);
	*s->progress = {};
	return {};
}

QString ManagerDock::syncAll()
{
	bool anyConnected = false;
	bool busy = false;
	for (const Service &s : services_) {
		if (!s.account->connected())
			continue;
		anyConnected = true;
		// Only connected ones: a platform still signing in (Twitch waits on its worker) isn't synced.
		busy = busy || s.worker->busy();
	}
	if (!anyConnected)
		return QStringLiteral("Connect an account first.");
	if (info_.title.isEmpty() && info_.category.isEmpty())
		return QStringLiteral("Enter a title or a category first.");
	if (busy)
		return QStringLiteral("Still working on the last sync. Try again in a moment.");
	for (const Service &s : services_) {
		if (!s.account->connected())
			continue;
		s.progress->sync = QStringLiteral("syncing");
		s.progress->error.clear();
		s.sync();
	}
	return {};
}

QString ManagerDock::handleCommand(const QJsonObject &command)
{
	const QString type = command.value("type").toString();
	if (type == QLatin1String("ready")) {
		pageReady_ = true;
		return {};
	}
	if (type == QLatin1String("setInfo")) {
		info_.title = Fields::clip(command.value("title").toString(), Fields::MAX_TITLE);
		info_.category = Fields::clip(command.value("category").toString(), Fields::MAX_CATEGORY);
		info_.description = Fields::clip(command.value("description").toString(), Fields::MAX_DESCRIPTION);
		SettingsStore::save(info_);
		return {};
	}
	if (type == QLatin1String("addField")) {
		const Field *field = Fields::find(command.value("id").toString());
		if (!field)
			return QStringLiteral("Unknown field.");
		if (!isConnected(QString::fromUtf8(field->platform)))
			return QStringLiteral("Connect %1 first.").arg(platformName(field->platform));
		if (!info_.added.contains(QString::fromUtf8(field->id)))
			info_.added.append(QString::fromUtf8(field->id));
		SettingsStore::save(info_);
		return {};
	}
	if (type == QLatin1String("removeField")) {
		info_.added.removeAll(command.value("id").toString());
		SettingsStore::save(info_);
		return {};
	}
	if (type == QLatin1String("connect"))
		return connectPlatform(command.value("id").toString());
	if (type == QLatin1String("cancelConnect"))
		return cancelConnect(command.value("id").toString());
	if (type == QLatin1String("disconnect"))
		return disconnectPlatform(command.value("id").toString());
	if (type == QLatin1String("sync"))
		return syncAll();
	return QStringLiteral("Unknown command.");
}
