#pragma once

#include <functional>
#include <vector>

#include <QJsonObject>

#include "accounts/accounts-store.hpp"
#include "accounts/kick.hpp"
#include "accounts/twitch.hpp"
#include "accounts/youtube.hpp"
#include "core/bridge-dock.hpp"
#include "settings-store.hpp"

// The Stream Manager dock: its page (manager.html), the stream info and the platform sign-ins.
// Twitch, YouTube and Kick can sign in and sync. Sign-in tokens never go to the page.
class ManagerDock : public BridgeDock {
	Q_OBJECT

public:
	explicit ManagerDock(QWidget *parent = nullptr);
	~ManagerDock() override;

private:
	// What the page shows for one platform besides its account.
	struct Progress {
		// Twitch only: the code the user enters at twitch.tv/activate.
		QString code;
		// Waiting for the user to finish signing in, in the browser.
		bool waiting = false;
		QString sync = QStringLiteral("idle");
		QString error;
	};

	void pushState() override;
	QString handleCommand(const QJsonObject &command) override;
	QString connectPlatform(const QString &id);
	QString cancelConnect(const QString &id);
	QString disconnectPlatform(const QString &id);
	QString syncAll();
	// One platform's sign-in, what the page shows for it, and how to drive it: the one place that
	// lists the platforms, so every rule (busy, connected, sync) is written once.
	struct Service {
		QString id;
		Account *account;
		Progress *progress;
		AccountService *worker;
		// False when this build has no client secret for the platform.
		bool available;
		std::function<void()> signIn;
		std::function<void()> cancel;
		std::function<void()> sync;
	};

	// Null for an unknown id.
	const Service *service(const QString &platformId) const;
	bool isConnected(const QString &platformId) const;
	void wire(AccountService &service, Account &account, Progress &progress);
	void setResult(Progress &progress, const QString &sync, const QString &error);

	StreamInfoStore::StreamInfo info_;
	Accounts accounts_;
	Twitch twitch_;
	YouTube youtube_;
	Kick kick_;
	Progress twitchProgress_;
	Progress youtubeProgress_;
	Progress kickProgress_;
	std::vector<Service> services_;
};
