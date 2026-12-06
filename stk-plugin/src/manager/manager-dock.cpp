#include "manager-dock.hpp"

#include <QDesktopServices>
#include <QJsonArray>
#include <QUrl>
#include <cstring>

#include <obs-module.h>
#include <plugin-support.h>

#include "core/platforms.hpp"
#include "manager-fields.hpp"

namespace {

QString platformName(const char *id)
{
	for (const Platform &platform : PLATFORMS)
		if (std::strcmp(platform.id, id) == 0)
			return QString::fromUtf8(platform.name);
	return QString::fromUtf8(id);
}

} // namespace

void ManagerDock::wire(AccountService &service, Account &account, Progress &progress)
{
	connect(&service, &AccountService::signedIn, this, [this, &account, &progress](const Account &signedIn) {
		account = signedIn;
		AccountsStore::save(accounts_);
		setResult(progress, QStringLiteral("idle"), {});
	});
	connect(&service, &AccountService::signInFailed, this, [this, &progress](const QString &message) {
		setResult(progress, QStringLiteral("failed"), message);
	});
	connect(&service, &AccountService::synced, this, [this, &account, &progress](const QString &refreshToken) {
		// Refresh tokens may work only once: the newest one must be saved or the sign-in is lost.
		if (!refreshToken.isEmpty())
			account.refreshToken = refreshToken;
		AccountsStore::save(accounts_);
		setResult(progress, QStringLiteral("synced"), {});
	});
	connect(&service, &AccountService::syncFailed, this,
		[this, &account, &progress](const QString &message, const QString &refreshToken, bool signedOut) {
			if (signedOut)
				account = {};
			else if (!refreshToken.isEmpty())
				account.refreshToken = refreshToken;
			AccountsStore::save(accounts_);
			setResult(progress, QStringLiteral("failed"), message);
		});
}

ManagerDock::ManagerDock(QWidget *parent)
	: BridgeDock("docks/manager.html", "STK Stream Manager", parent),
	  info_(StreamInfoStore::load()),
	  accounts_(AccountsStore::load())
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
}

ManagerDock::~ManagerDock() = default;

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
	sendState(state);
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
	AccountsStore::save(accounts_);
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
	if (type == QLatin1String("setInfo")) {
		info_.title = Fields::clip(command.value("title").toString(), Fields::MAX_TITLE);
		info_.category = Fields::clip(command.value("category").toString(), Fields::MAX_CATEGORY);
		info_.description = Fields::clip(command.value("description").toString(), Fields::MAX_DESCRIPTION);
		StreamInfoStore::save(info_);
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
		StreamInfoStore::save(info_);
		return {};
	}
	if (type == QLatin1String("removeField")) {
		info_.added.removeAll(command.value("id").toString());
		StreamInfoStore::save(info_);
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
