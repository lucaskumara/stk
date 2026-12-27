#include "chat-dock.hpp"

#include <QDesktopServices>
#include <QFileInfo>
#include <QJsonDocument>
#include <QLabel>
#include <QResizeEvent>
#include <QShowEvent>
#include <QSet>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <obs-module.h>
#include <plugin-support.h>

#include "browser-start.hpp"
#include "page-file.hpp"
#include "settings-store.hpp"
#include "third-party/browser-panel.hpp"

namespace {

constexpr int BROWSER_INIT_POLL_MS = 50;
// A browser that is still starting when OBS exits is ready well within this.
constexpr int BROWSER_START_MAX_MS = 3000;
// YouTube is checked on a steady beat, so the page can count down to the next check: often while its
// chat is on screen waiting for a stream, less when out of sight, and now and then once live to catch
// the stream ending or a new one starting.
constexpr int YOUTUBE_WATCHING_MS = 10 * 1000;
constexpr int YOUTUBE_AWAY_MS = 30 * 1000;
constexpr int YOUTUBE_LIVE_MS = 60 * 1000;
constexpr const char *TITLE_PREFIX = "stk:";
constexpr int MAX_COMMAND_LENGTH = 4 * 1024;
// No dock is this big; a slot outside it is a bad report.
constexpr int MAX_SLOT_PIXELS = 10000;

std::string urlString(const QString &file)
{
	return QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded).toStdString();
}

// Indexed by ChatDock::LiveStatus, so keep the two in the same order.
QString liveName(int status)
{
	static const char *names[] = {"unknown", "checking", "live", "offline", "notFound", "failed"};
	return QString::fromLatin1(names[status]);
}

} // namespace

ChatDock::ChatDock(QWidget *parent) : QWidget(parent), youtube_(this)
{
	std::vector<ChatConfig> configs;
	for (const Platform &platform : PLATFORMS) {
		ChatConfig config;
		config.id = QString::fromUtf8(platform.id);
		config.name = QString::fromUtf8(platform.name);
		configs.push_back(config);
	}
	const SettingsStore::DockSettings settings = SettingsStore::load(configs);
	activeId_ = settings.activeId;
	layout_ = settings.layout;
	for (const ChatConfig &config : configs) {
		Chat chat;
		chat.config = config;
		chats_.push_back(chat);
	}

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSpacing(0);
	if (!createPage()) {
		auto *notice = new QLabel(QStringLiteral("STK Chat needs OBS's browser support (obs-browser), "
							 "which isn't available in this copy of OBS."),
					  this);
		notice->setWordWrap(true);
		notice->setMargin(12);
		layout->addWidget(notice);
	}

	connect(&youtube_, &YouTubeLive::finished, this, &ChatDock::onYouTubeResult);
	youtubeTimer_ = new QTimer(this);
	youtubeTimer_->setSingleShot(true);
	connect(youtubeTimer_, &QTimer::timeout, this, &ChatDock::checkYouTube);
	QTimer::singleShot(0, this, &ChatDock::checkYouTube);

	obs_frontend_add_event_callback(frontendCallback, this);
}

ChatDock::~ChatDock()
{
	obs_frontend_remove_event_callback(frontendCallback, this);
}

void ChatDock::frontendCallback(enum obs_frontend_event event, void *data)
{
	// Straight away, not queued: OBS shuts its browser down right after this event.
	if (event == OBS_FRONTEND_EVENT_EXIT)
		static_cast<ChatDock *>(data)->onObsExit();
}

void ChatDock::onObsExit()
{
	page_.close();
	for (QTimer *timer : findChildren<QTimer *>(Qt::FindDirectChildrenOnly))
		timer->stop();
	// Last, because Qt keeps running meanwhile.
	finishStarting(findChildren<BrowserStart *>(Qt::FindDirectChildrenOnly), BROWSER_START_MAX_MS);
}

bool ChatDock::createPage()
{
	// Kept for the life of OBS, as OBS keeps its own: the browser widgets come from it.
	static QCef *cef = obs_browser_init_panel();
	if (!cef)
		return false;
	cef_ = cef;

	char *path = obs_module_file("dock/index.html");
	if (!path) {
		obs_log(LOG_WARNING, "The dock page (data/dock/index.html) is missing from the plugin");
		return false;
	}
	pageFile_ = absolutePageFile(QString::fromUtf8(path));
	bfree(path);

	cef->init_browser();
	auto *waitTimer = new QTimer(this);
	connect(waitTimer, &QTimer::timeout, this, [this, waitTimer] {
		if (!cef_->initialized())
			return;
		waitTimer->deleteLater();

		// Chats get their own cookie store, kept between sessions, so signing in to a platform's
		// chat once keeps you signed in there (and lets its own send box work).
		static QCefCookieManager *cookies = cef_->create_cookie_manager("stk_chat", true);
		cookies_ = cookies;

		QCefWidget *panel = cef_->create_widget(this, urlString(pageFile_), nullptr);
		if (!panel) {
			obs_log(LOG_WARNING, "Could not create the dock's browser panel");
			return;
		}
		new BrowserStart(panel, this);
		// String-based connections: QCefWidget's meta-object lives in obs-browser, not in this plugin.
		connect(panel, SIGNAL(titleChanged(QString)), this, SLOT(onPageTitle(QString)));
		connect(panel, SIGNAL(urlChanged(QString)), this, SLOT(onPageUrl(QString)));
		layout()->addWidget(panel);
		page_.attach(panel);
	});
	waitTimer->start(BROWSER_INIT_POLL_MS);
	return true;
}

void ChatDock::onPageUrl(const QString &url)
{
	if (page_.isClosed())
		return;
	// The page has no links of its own, so anywhere else got there by accident: go back.
	const QUrl current(url);
	if (current.isEmpty() || current.scheme() == QLatin1String("about"))
		return;
	if (current.isLocalFile() && QFileInfo(current.toLocalFile()) == QFileInfo(pageFile_))
		return;
	page_.setReady(false);
	page_.panel()->setURL(urlString(pageFile_));
}

bool ChatDock::chatReady(const Chat &chat) const
{
	if (!chat.config.isOn())
		return false;
	return !chat.config.isYouTube() || !chat.videoId.isEmpty();
}

void ChatDock::pushState()
{
	if (!page_.isReady())
		return;

	QJsonArray chats;
	for (const Chat &chat : chats_) {
		QJsonObject entry{
			{"id", chat.config.id},
			{"name", chat.config.name},
			{"channel", Channels::displayName(chat.config)},
			{"configured", chat.config.isConfigured()},
			{"enabled", chat.config.enabled},
			{"locked", chat.config.locked},
			{"live", liveName(int(chat.live))},
			{"ready", chatReady(chat)},
		};
		if (chat.config.isYouTube() && youtubeTimer_->isActive())
			entry.insert("nextCheck", youtubeTimer_->remainingTime());
		chats.append(entry);
	}
	const QJsonObject state{{"active", activeId_.isEmpty() ? QJsonValue() : QJsonValue(activeId_)},
				{"layout", layout_},
				{"chats", chats}};
	page_.send(QJsonObject{{"type", "state"}, {"state", state}});
}

void ChatDock::onPageTitle(const QString &title)
{
	if (page_.isClosed())
		return;
	if (!title.startsWith(QLatin1String(TITLE_PREFIX)) || title.size() > MAX_COMMAND_LENGTH)
		return;

	const QJsonObject command =
		QJsonDocument::fromJson(title.mid(QLatin1String(TITLE_PREFIX).size()).toUtf8()).object();
	const QJsonValue seq = command.value("seq");
	if (!seq.isDouble())
		return;

	const QString problem = handleCommand(command);
	QJsonObject ack{{"type", "ack"}, {"seq", seq}};
	if (!problem.isEmpty())
		ack.insert("error", problem);
	page_.send(ack);
	// A new tab, layout or channel can bring the YouTube chat into view: check it sooner.
	scheduleYouTube();
	pushState();
	applySlots();
}

ChatDock::Chat *ChatDock::findChat(const QString &id)
{
	for (Chat &chat : chats_) {
		if (chat.config.id == id)
			return &chat;
	}
	return nullptr;
}

QString ChatDock::handleCommand(const QJsonObject &command)
{
	const QString type = command.value("type").toString();
	if (type == "ready") {
		page_.setReady(true);
		return QString();
	}
	if (type == "setSlots")
		return setSlots(command.value("slots").toArray());
	if (type == "setLayout") {
		const QString layout = command.value("layout").toString();
		if (!SettingsStore::isLayout(layout))
			return QStringLiteral("Unknown layout.");
		layout_ = layout;
		saveSettings();
		return QString();
	}
	if (type == "setOrder")
		return setOrder(command.value("order").toArray());

	Chat *chat = findChat(command.value("id").toString());
	if (!chat)
		return QStringLiteral("Unknown platform.");

	if (type == "selectTab") {
		activeId_ = chat->config.id;
		saveSettings();
		return QString();
	}
	if (type == "openChannel") {
		if (!chat->config.isConfigured())
			return QStringLiteral("Add a channel first.");
		// Built from the saved channel, never from the page.
		QDesktopServices::openUrl(QUrl(Channels::channelPageUrl(chat->config)));
		return QString();
	}
	if (type == "setLocked") {
		chat->config.locked = command.value("locked").toBool();
		saveSettings();
		return QString();
	}
	const QString locked = QStringLiteral("Unlock %1 first.").arg(chat->config.name);
	if (type == "setEnabled") {
		if (chat->config.locked)
			return locked;
		if (!chat->config.isConfigured())
			return QStringLiteral("Add a channel first.");
		chat->config.enabled = command.value("enabled").toBool();
		saveSettings();
		if (chat->config.enabled && chat->config.isYouTube())
			checkYouTube();
		return QString();
	}
	if (type == "save")
		return chat->config.locked ? locked : saveChannel(*chat, command.value("channel").toString());
	return QStringLiteral("Unknown command.");
}

QString ChatDock::setOrder(const QJsonArray &order)
{
	QSet<QString> seen;
	std::vector<Chat> reordered;
	for (const QJsonValue &value : order) {
		const QString id = value.toString();
		Chat *chat = findChat(id);
		if (!chat || seen.contains(id))
			return QStringLiteral("Unknown platform.");
		seen.insert(id);
		reordered.push_back(*chat);
	}
	if (reordered.size() != chats_.size())
		return QStringLiteral("Unknown platform.");
	chats_ = std::move(reordered);
	saveSettings();
	return QString();
}

QString ChatDock::saveChannel(Chat &chat, const QString &input)
{
	QString problem;
	const QString channel = Channels::normalise(chat.config.id, input, problem);
	if (!problem.isEmpty())
		return problem;

	const bool changed = channel != chat.config.channel;
	// A newly added channel starts switched on, and opens if nothing else is.
	if (!chat.config.isConfigured()) {
		chat.config.enabled = true;
		if (!findChat(activeId_) || !findChat(activeId_)->config.enabled)
			activeId_ = chat.config.id;
	}
	chat.config.channel = channel;
	if (changed) {
		chat.videoId.clear();
		chat.live = LiveStatus::Unknown;
		chat.panelUrl.clear(); // reloads the chat panel with the new channel next time it shows
	}
	saveSettings();
	if (changed && chat.config.isYouTube())
		checkYouTube();
	return QString();
}

void ChatDock::saveSettings()
{
	std::vector<ChatConfig> configs;
	for (const Chat &chat : chats_)
		configs.push_back(chat.config);
	SettingsStore::save(configs, {activeId_, layout_});
}

QString ChatDock::setSlots(const QJsonArray &list)
{
	QMap<QString, QRect> placed;
	for (const QJsonValue &value : list) {
		const QJsonObject slot = value.toObject();
		const QString id = slot.value("id").toString();
		if (!findChat(id) || placed.contains(id))
			return QStringLiteral("Unknown platform.");
		int numbers[4];
		const char *keys[] = {"x", "y", "w", "h"};
		for (int i = 0; i < 4; ++i) {
			const QJsonValue number = slot.value(keys[i]);
			if (!number.isDouble() || number.toDouble() < 0 || number.toDouble() > MAX_SLOT_PIXELS)
				return QStringLiteral("Bad slot.");
			numbers[i] = qRound(number.toDouble());
		}
		placed.insert(id, QRect(numbers[0], numbers[1], numbers[2], numbers[3]));
	}
	slots_ = placed;
	return QString();
}

void ChatDock::showEvent(QShowEvent *event)
{
	QWidget::showEvent(event);
	scheduleYouTube();
	pushState();
}

void ChatDock::resizeEvent(QResizeEvent *event)
{
	QWidget::resizeEvent(event);
	// The page reports new slots once it has laid out again; until then keep the panels in place.
	applySlots();
}

void ChatDock::applySlots()
{
	if (!page_.panel())
		return;
	const QPoint origin = page_.panel()->geometry().topLeft();
	for (Chat &chat : chats_) {
		const auto slot = slots_.constFind(chat.config.id);
		const bool show = slot != slots_.constEnd() && !slot->isEmpty() && chatReady(chat);
		if (!show) {
			if (chat.panel)
				chat.panel->hide();
			continue;
		}
		QCefWidget *panel = chatPanel(chat);
		if (!panel)
			continue;
		panel->setGeometry(slot->translated(origin).intersected(rect()));
		panel->show();
		panel->raise();
	}
}

QCefWidget *ChatDock::chatPanel(Chat &chat)
{
	const QString url = Channels::chatUrl(chat.config, chat.videoId);
	if (url.isEmpty())
		return nullptr;
	if (!chat.panel) {
		// A child of the dock, not in its layout: it sits over the page where the page says.
		chat.panel = cef_->create_widget(this, url.toStdString(), cookies_);
		if (!chat.panel) {
			obs_log(LOG_WARNING, "Could not create a chat panel");
			return nullptr;
		}
		new BrowserStart(chat.panel, this);
		chat.panelUrl = url;
	} else if (chat.panelUrl != url) {
		chat.panel->setURL(url.toStdString());
		chat.panelUrl = url;
	}
	return chat.panel;
}

bool ChatDock::youtubeInView() const
{
	return isVisible() && (layout_ != QLatin1String("tabs") || activeId_ == QLatin1String("youtube"));
}

void ChatDock::scheduleYouTube()
{
	if (page_.isClosed())
		return;
	Chat *chat = findChat(QStringLiteral("youtube"));
	if (!chat || !chat->config.isOn()) {
		youtubeTimer_->stop();
		return;
	}
	const int interval = chat->live == LiveStatus::Live ? YOUTUBE_LIVE_MS
			     : youtubeInView()              ? YOUTUBE_WATCHING_MS
							    : YOUTUBE_AWAY_MS;
	// Only ever brought forward, so the countdown on screen never jumps back.
	if (youtubeTimer_->isActive() && youtubeTimer_->remainingTime() <= interval)
		return;
	youtubeTimer_->start(interval);
}

void ChatDock::checkYouTube()
{
	if (page_.isClosed())
		return;
	Chat *chat = findChat(QStringLiteral("youtube"));
	if (!chat || !chat->config.isOn()) {
		youtubeTimer_->stop();
		return;
	}
	// The next check is timed from this one's start, so checks keep a steady beat however long
	// YouTube takes to answer.
	youtubeTimer_->stop();
	scheduleYouTube();
	if (youtube_.busy())
		return;
	// Only the first check shows as checking: a re-check keeps what the page shows until it finds
	// something new.
	if (chat->live == LiveStatus::Unknown)
		chat->live = LiveStatus::Checking;
	youtube_.lookup(chat->config.channel);
	pushState();
}

void ChatDock::onYouTubeResult(const QString &channel, YouTubeLive::Status status, const QString &videoId)
{
	if (page_.isClosed())
		return;
	Chat *chat = findChat(QStringLiteral("youtube"));
	if (!chat)
		return;
	// The channel changed while the check ran: its result is about the old one. Check the new one.
	if (chat->config.channel != channel) {
		checkYouTube();
		return;
	}

	switch (status) {
	case YouTubeLive::Status::Live:
		chat->live = LiveStatus::Live;
		chat->videoId = videoId;
		break;
	case YouTubeLive::Status::Offline:
		chat->live = LiveStatus::Offline;
		chat->videoId.clear();
		break;
	case YouTubeLive::Status::NotFound:
		chat->live = LiveStatus::NotFound;
		chat->videoId.clear();
		break;
	case YouTubeLive::Status::Failed:
		// Keep showing a chat that was working; a network blip shouldn't close it.
		if (chat->videoId.isEmpty())
			chat->live = LiveStatus::Failed;
		break;
	}
	// Going live or off air changes how often to check.
	scheduleYouTube();
	pushState();
	applySlots();
}
