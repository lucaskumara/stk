#include "settings-store.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>

#include <obs-module.h>
#include <plugin-support.h>

#include "manager-fields.hpp"
#include "secret-store.hpp"

namespace {

// The real file is a few KB at most; anything much bigger is not ours.
constexpr qint64 MAX_FILE_BYTES = 64 * 1024;

QString configPath(const char *name)
{
	char *path = obs_module_config_path(name);
	const QString result = QString::fromUtf8(path);
	bfree(path);
	return result;
}

} // namespace

namespace SettingsStore {

StreamInfo load()
{
	StreamInfo info;
	QFile file(configPath("stream-info.json"));
	if (!file.exists() || file.size() > MAX_FILE_BYTES || !file.open(QIODevice::ReadOnly))
		return info;

	const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
	info.title = Fields::clip(root.value("title").toString(), Fields::MAX_TITLE);
	info.category = Fields::clip(root.value("category").toString(), Fields::MAX_CATEGORY);
	info.description = Fields::clip(root.value("description").toString(), Fields::MAX_DESCRIPTION);
	QStringList added;
	for (const QJsonValue &value : root.value("added").toArray())
		added.append(value.toString());
	info.added = Fields::sanitise(added);
	return info;
}

void save(const StreamInfo &info)
{
	const QString path = configPath("stream-info.json");
	QDir().mkpath(QFileInfo(path).absolutePath());
	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		obs_log(LOG_WARNING, "Could not save stream info");
		return;
	}
	file.write(QJsonDocument(QJsonObject{{"title", info.title},
					     {"category", info.category},
					     {"description", info.description},
					     {"added", QJsonArray::fromStringList(info.added)}})
			   .toJson());
	if (!file.commit())
		obs_log(LOG_WARNING, "Could not save stream info");
}

} // namespace SettingsStore

namespace {

SettingsStore::Account readAccount(const QJsonObject &entry)
{
	SettingsStore::Account account;
	QString token;
	// Only an encrypted token counts: anything else (another user's, a hand-edited file) means signing in again.
	if (SecretStore::unprotect(entry.value("refreshToken").toString(), token) != SecretStore::Result::Ok)
		return account;
	account.userId = entry.value("userId").toString();
	account.login = entry.value("login").toString();
	account.refreshToken = token;
	return account;
}

void writeAccount(QJsonObject &root, const char *key, const SettingsStore::Account &account)
{
	if (!account.connected())
		return;
	const QString token = SecretStore::protect(account.refreshToken);
	// Failing closed: a token that can't be encrypted isn't written at all.
	if (!token.isEmpty())
		root.insert(key, QJsonObject{{"userId", account.userId}, {"login", account.login}, {"refreshToken", token}});
}

} // namespace

namespace SettingsStore {

Accounts loadAccounts()
{
	Accounts accounts;
	QFile file(configPath("accounts.json"));
	if (!file.exists() || file.size() > MAX_FILE_BYTES || !file.open(QIODevice::ReadOnly))
		return accounts;

	const QJsonObject root = QJsonDocument::fromJson(file.readAll()).object();
	accounts.twitch = readAccount(root.value("twitch").toObject());
	accounts.youtube = readAccount(root.value("youtube").toObject());
	accounts.kick = readAccount(root.value("kick").toObject());
	return accounts;
}

void saveAccounts(const Accounts &accounts)
{
	QJsonObject root;
	writeAccount(root, "twitch", accounts.twitch);
	writeAccount(root, "youtube", accounts.youtube);
	writeAccount(root, "kick", accounts.kick);
	const QString path = configPath("accounts.json");
	QDir().mkpath(QFileInfo(path).absolutePath());
	QSaveFile file(path);
	if (!file.open(QIODevice::WriteOnly)) {
		obs_log(LOG_WARNING, "Could not save sign-ins");
		return;
	}
	// Off Windows the tokens are stored unencrypted. Only after open() is there a file to restrict, and
	// it is still empty.
	file.setPermissions(QFile::ReadOwner | QFile::WriteOwner);
	file.write(QJsonDocument(root).toJson());
	if (!file.commit())
		obs_log(LOG_WARNING, "Could not save sign-ins");
}

} // namespace SettingsStore
