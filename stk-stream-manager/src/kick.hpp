#pragma once

#include <QString>

#include "settings-store.hpp"
#include "worker.hpp"

class Loopback;

// Signs in to Kick and sets the channel's title and category. Results arrive on the Qt thread through
// the signals.
//
// Sign-in is OAuth 2.1 with PKCE: Loopback opens Kick's sign-in page in the browser and listens on
// localhost (KickApi::PORT) for Kick to send the browser back with a code, then the code is traded for
// tokens on the worker thread. Kick requires the client secret for that, built in from kick-secret.txt.
class Kick : public Worker {
	Q_OBJECT

public:
	using Account = SettingsStore::Account;

	explicit Kick(QObject *parent = nullptr);
	~Kick() override;

	// False when this build has no client secret (kick-secret.txt was missing).
	static bool available();

	void signIn();
	// Stops a sign-in that is waiting for the browser.
	void cancel();
	void sync(const Account &account, const QString &title, const QString &category);

signals:
	void signedIn(const SettingsStore::Account &account);
	void signInFailed(const QString &message);
	void synced(const QString &refreshToken);
	// An empty refreshToken with signedOut means the sign-in is gone and must be done again.
	void syncFailed(const QString &message, const QString &refreshToken, bool signedOut);

private:
	void exchange(const QString &code, const QString &verifier);

	Loopback *loopback_;
};
