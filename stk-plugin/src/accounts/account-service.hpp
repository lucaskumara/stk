#pragma once

#include <string>

#include <QString>

#include "accounts-store.hpp"
#include "core/worker.hpp"
#include "oauth.hpp"

// What Twitch, Kick and YouTube have in common: a sign-in and a sync on a worker thread, one job at a
// time, with the results arriving on the Qt thread through these signals.
class AccountService : public Worker {
	Q_OBJECT

public:
	// `platform` is the name the messages use, such as "Twitch".
	AccountService(const QString &platform, QObject *parent);

signals:
	void signedIn(const Account &account);
	void signInFailed(const QString &message);
	void synced(const QString &refreshToken);
	// An empty refreshToken with signedOut means the sign-in is gone and must be done again.
	void syncFailed(const QString &message, const QString &refreshToken, bool signedOut);

protected:
	// The first step of every sync, on the worker thread: trades the saved refresh token at `url` (posting
	// `form`) for new tokens. On failure it reports syncFailed and returns false. Otherwise tokens.refresh
	// is the token to save from now on (the old one when the platform sent none).
	bool refreshOrFail(const std::string &url, const std::string &form, const QString &refreshToken,
			   bool requireRefresh, OAuth::Tokens &tokens);

	const QString noConnection_;

private:
	const QString signedOut_;
};
