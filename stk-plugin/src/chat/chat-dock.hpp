#pragma once

#include <QJsonArray>
#include <QJsonObject>
#include <QMap>
#include <QRect>
#include <vector>

#include "chat-platforms.hpp"
#include "core/bridge-dock.hpp"
#include "youtube-live.hpp"

struct QCefCookieManager;
class QCefWidget;
class QTimer;

// The Chat dock is two kinds of browser panel in one widget:
// - its page (chat.html) fills the dock and draws everything of ours: header, tabs or section heads,
//   settings and empty states.
// - one chat panel per platform, created when first shown: that platform's own popout chat page.
//   Chats stay loaded while hidden, so switching tabs or layouts keeps their history.
// The page lays out the chosen layout (tabs, stacked, side by side) and reports where each chat goes
// ("slots", in CSS pixels from its top-left). C++ puts the chat panels over the page at those places
// and hides the rest, so the layouts live entirely in the page.
class ChatDock : public BridgeDock {
	Q_OBJECT

public:
	explicit ChatDock(QWidget *parent = nullptr);
	~ChatDock() override;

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

	void pushState() override;
	QString handleCommand(const QJsonObject &command) override;
	void afterCommand() override;
	void pageCreated() override;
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
	QString layout_ = QStringLiteral("tabs");
	// Where the page wants each chat shown, by platform id. A chat with no slot is hidden.
	QMap<QString, QRect> slots_;

	QCefCookieManager *cookies_ = nullptr;

	YouTubeLive youtube_;
	QTimer *youtubeTimer_;
};
