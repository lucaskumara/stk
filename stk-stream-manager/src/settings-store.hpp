#pragma once

#include <QString>
#include <QStringList>

// stream-info.json in OBS's per-module config folder: the title, category and optional fields the user
// has typed. Nothing here is secret; sign-in tokens will not be kept here.
namespace SettingsStore {

struct StreamInfo {
	QString title;
	QString category;
	QString description;
	// Optional fields on the form, in the order added (ids from manager-fields.hpp).
	QStringList added;
};

StreamInfo load();
void save(const StreamInfo &info);

} // namespace SettingsStore

// accounts.json beside it: who is signed in where. Refresh tokens are encrypted with SecretStore (DPAPI
// on Windows) and never leave C++.
namespace SettingsStore {

struct Account {
	QString userId;
	QString login;
	QString refreshToken;

	bool connected() const { return !userId.isEmpty() && !refreshToken.isEmpty(); }
};

struct Accounts {
	Account twitch;
	Account youtube;
	Account kick;
};

Accounts loadAccounts();
void saveAccounts(const Accounts &accounts);

} // namespace SettingsStore
