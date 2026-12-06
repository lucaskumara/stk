#pragma once

#include <optional>

#include <QString>

#include "account-service.hpp"

class Loopback;

// Signs in to YouTube and sets the title and description of the channel's live broadcast (the live one,
// else the next scheduled one). Results arrive on the Qt thread through the signals.
//
// Sign-in is Google's OAuth for desktop apps with PKCE, through Loopback like Kick. Google requires the
// client secret even so (it isn't treated as secret for desktop apps), built in from youtube-secret.txt.
// YouTube's API can't set the game, so the category isn't synced.
class YouTube : public AccountService {
	Q_OBJECT

public:
	explicit YouTube(QObject *parent = nullptr);
	~YouTube() override;

	// False when this build has no client secret (youtube-secret.txt was missing).
	static bool available();

	void signIn();
	// Stops a sign-in that is waiting for the browser.
	void cancel();
	// description is set only when given.
	void sync(const Account &account, const QString &title, const std::optional<QString> &description);

private:
	void exchange(const QString &code, const QString &verifier);

	Loopback *loopback_;
};
