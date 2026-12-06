#pragma once

#include <QString>

#include "settings-store.hpp"
#include "worker.hpp"

// Signs in to Twitch and sets the channel's title and category, on a worker thread. One job at a time;
// results arrive on the Qt thread through the signals.
//
// Sign-in is Twitch's device code flow: Twitch gives a short code, the user approves it at
// twitch.tv/activate in their browser, and the plugin polls until they have. No client secret.
class Twitch : public Worker {
	Q_OBJECT

public:
	using Account = SettingsStore::Account;

	explicit Twitch(QObject *parent = nullptr);
	~Twitch() override;

	void signIn();
	// Stops a sign-in that is waiting for the user.
	void cancel();
	// Refreshes the sign-in first: Twitch's refresh tokens work once, so every result carries the new one.
	void sync(const Account &account, const QString &title, const QString &category);

signals:
	void codeReady(const QString &userCode, const QString &uri);
	void signedIn(const SettingsStore::Account &account);
	void signInFailed(const QString &message);
	void synced(const QString &refreshToken);
	// An empty refreshToken with signedOut means the sign-in is gone and must be done again.
	void syncFailed(const QString &message, const QString &refreshToken, bool signedOut);
};
