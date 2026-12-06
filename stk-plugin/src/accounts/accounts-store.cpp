#include "accounts-store.hpp"

#include <QJsonObject>

#include "core/json-file.hpp"
#include "core/secret-store.hpp"

namespace {

constexpr const char *FILE_NAME = "accounts.json";

Account readAccount(const QJsonObject &entry)
{
	Account account;
	QString token;
	// A token that can't be decrypted (another user's, a hand-edited file) means signing in again.
	if (!SecretStore::unprotect(entry.value("refreshToken").toString(), token, SecretStore::SIGN_IN))
		return account;
	account.userId = entry.value("userId").toString();
	account.login = entry.value("login").toString();
	account.refreshToken = token;
	return account;
}

void writeAccount(QJsonObject &root, const char *key, const Account &account)
{
	if (!account.connected())
		return;
	const QString token = SecretStore::protect(account.refreshToken, SecretStore::SIGN_IN);
	// Failing closed: a token that can't be encrypted isn't written at all.
	if (!token.isEmpty())
		root.insert(key, QJsonObject{{"userId", account.userId}, {"login", account.login}, {"refreshToken", token}});
}

} // namespace

namespace AccountsStore {

Accounts load()
{
	const QJsonObject root = JsonFile::read(FILE_NAME);
	Accounts accounts;
	accounts.twitch = readAccount(root.value("twitch").toObject());
	accounts.youtube = readAccount(root.value("youtube").toObject());
	accounts.kick = readAccount(root.value("kick").toObject());
	return accounts;
}

void save(const Accounts &accounts)
{
	QJsonObject root;
	writeAccount(root, "twitch", accounts.twitch);
	writeAccount(root, "youtube", accounts.youtube);
	writeAccount(root, "kick", accounts.kick);
	JsonFile::write(FILE_NAME, root, "sign-ins");
}

} // namespace AccountsStore
