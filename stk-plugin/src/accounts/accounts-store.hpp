#pragma once

#include <QString>

// Who is signed in where: accounts.json. Refresh tokens are encrypted with SecretStore (DPAPI on Windows)
// and never leave C++.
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

namespace AccountsStore {

Accounts load();
void save(const Accounts &accounts);

} // namespace AccountsStore
