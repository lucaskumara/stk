#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QRect>
#include <QWidget>
#include <vector>

#include <obs-frontend-api.h>

#include "chat-platforms.hpp"
#include "page-link.hpp"
#include "youtube-live.hpp"

struct QCef;
struct QCefCookieManager;
class QCefWidget;
class QTimer;

// The dock is two kinds of browser panel in one widget:
// - the page (data/dock/index.html, built from dock-ui/) fills the dock and draws everything of ours:
//   header, tabs or section heads, settings and empty states. It is bundled with the plugin and
//   never loads anything from the web.
// - one chat panel per platform, created when first shown: that platform's own popout chat page.
//   Chats stay loaded while hidden, so switching tabs or layouts keeps their history.
// The page lays out the chosen layout (tabs, stacked, side by side) and reports where each chat goes
// ("slots", in CSS pixels from its top-left). C++ puts the chat panels over the page at those places
// and hides the rest, so the layouts live entirely in the page.
//
// The page and C++ talk like STK Multistream's dock:
//   page -> C++: the page sets document.title to "stk:" + JSON command; we read titleChanged.
//   C++ -> page: we run window.stkReceive(<json>) with the state or an ack for a command.
class ChatDock : public QWidget {
	Q_OBJECT

public:
	explicit ChatDock(QWidget *parent = nullptr);
	~ChatDock() override;

private slots:
	void onPageTitle(const QString &title);
	void onPageUrl(const QString &url);

private:
	enum class LiveStatus { Unknown, Checking, Live, Offline, NotFound, Failed };

	struct Chat {
		ChatConfig config;
		// YouTube only: the live video whose chat to show, and what the last check found.
		QString videoId;
		LiveStatus live = LiveStatus::Unknown;
		QCefWidget *panel = nullptr;
		QString panelUrl;
	};

	static void frontendCallback(enum obs_frontend_event event, void *data);
	void onObsExit();

	bool createPage();
	void pushState();
	QString handleCommand(const QJsonObject &command);
	QString setOrder(const QJsonArray &order);
	QString saveChannel(Chat &chat, const QString &input);
	Chat *findChat(const QString &id);
	void saveSettings();

	void resizeEvent(QResizeEvent *event) override;
	void showEvent(QShowEvent *event) override;

	QString setSlots(const QJsonArray &list);
	void applySlots();
	bool chatReady(const Chat &chat) const;
	QCefWidget *chatPanel(Chat &chat);

	void checkYouTube();
	void scheduleYouTube();
	bool youtubeInView() const;
	void onYouTubeResult(const QString &channel, YouTubeLive::Status status, const QString &videoId);

	std::vector<Chat> chats_;
	QString activeId_;
	QString layout_; // set from the saved settings in the constructor
	// Where the page wants each chat shown, by platform id. A chat with no slot is hidden.
	QMap<QString, QRect> slots_;

	QCef *cef_ = nullptr;
	QCefCookieManager *cookies_ = nullptr;
	PageLink<QCefWidget> page_;
	QString pageFile_;

	YouTubeLive youtube_;
	QTimer *youtubeTimer_;
};
