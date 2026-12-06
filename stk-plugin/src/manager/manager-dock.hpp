#pragma once

#include <functional>
#include <vector>

#include <QJsonObject>
#include <QWidget>

#include "accounts/kick.hpp"
#include "accounts/accounts-store.hpp"
#include "settings-store.hpp"
#include "accounts/twitch.hpp"
#include "accounts/youtube.hpp"

struct QCef;
class QCefWidget;

// The dock is one browser panel showing the page (data/docks/manager.html, built from dock-ui/). It is
// bundled with the plugin and never loads anything from the web.
//
// The page and C++ talk like STK Multistream's dock:
//   page -> C++: the page sets document.title to "stk:" + JSON command; we read titleChanged.
//   C++ -> page: we run window.stkReceive(<json>) with the state or an ack for a command.
// Twitch, YouTube and Kick can sign in and sync.
class ManagerDock : public QWidget {
	Q_OBJECT

public:
	explicit ManagerDock(QWidget *parent = nullptr);
	~ManagerDock() override;

private slots:
	void onPageTitle(const QString &title);
	void onPageUrl(const QString &url);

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

	bool createPage();
	void sendToPage(const QJsonObject &message);
	void pushState();
	QString handleCommand(const QJsonObject &command);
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
		Worker *worker;
		// False when this build has no client secret for the platform.
		bool available;
		std::function<void()> signIn;
		std::function<void()> cancel;
		std::function<void()> sync;
	};

	// Null for an unknown id.
	const Service *service(const QString &platformId) const;
	bool isConnected(const QString &platformId) const;
	template<class S>
	void wire(S &service, Account &account, Progress &progress);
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
	QCef *cef_ = nullptr;
	QCefWidget *page_ = nullptr;
	QString pageFile_;
	bool pageReady_ = false;
};
