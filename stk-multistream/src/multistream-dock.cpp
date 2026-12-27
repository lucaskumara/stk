#include "multistream-dock.hpp"

#include <QDesktopServices>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLabel>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

#include <obs-module.h>
#include <plugin-support.h>

#include "browser-start.hpp"
#include "page-file.hpp"
#include "settings-store.hpp"
#include "streaming-stopped.hpp"
#include "third-party/browser-panel.hpp"

namespace {

constexpr int MAIN_SERVICE_POLL_MS = 2000;
constexpr int STATS_POLL_MS = 2000;
constexpr int BROWSER_INIT_POLL_MS = 50;
// A browser that is still starting when OBS exits is ready well within this.
constexpr int BROWSER_START_MAX_MS = 3000;
constexpr const char *TITLE_PREFIX = "stk:";
// The longest real command is a save with a key and URL at their limits, well under this.
constexpr int MAX_COMMAND_LENGTH = 8 * 1024;

QString stateName(ExtraStreams::State state)
{
	switch (state) {
	case ExtraStreams::State::Connecting:
		return QStringLiteral("connecting");
	case ExtraStreams::State::Live:
		return QStringLiteral("live");
	case ExtraStreams::State::Reconnecting:
		return QStringLiteral("reconnecting");
	case ExtraStreams::State::Error:
		return QStringLiteral("error");
	case ExtraStreams::State::Idle:
		break;
	}
	return QStringLiteral("idle");
}

std::string pageUrlString(const QString &file)
{
	return QUrl::fromLocalFile(file).toString(QUrl::FullyEncoded).toStdString();
}

// Strips whitespace a paste may carry; Validation rejects anything else unusual.
QString pastedValue(const QJsonValue &value)
{
	return value.toString().trimmed();
}

// The saved destinations, in the user's order.
std::vector<DestinationConfig> loadDestinations()
{
	std::vector<DestinationConfig> configs;
	for (const Platform &platform : PLATFORMS)
		configs.push_back(makeDestination(platform));

	// Re-saving upgrades a key an older version stored unprotected.
	if (SettingsStore::load(configs))
		SettingsStore::save(configs);
	return configs;
}

QLabel *makeBrowserMissingNotice(QWidget *parent)
{
	auto *notice = new QLabel(QStringLiteral("STK Multistream needs OBS's browser support (obs-browser), "
						 "which isn't available in this copy of OBS."),
				  parent);
	notice->setWordWrap(true);
	notice->setMargin(12);
	return notice;
}

} // namespace

MultistreamDock::MultistreamDock(QWidget *parent) : QWidget(parent), streams_(this)
{
	for (const DestinationConfig &config : loadDestinations())
		rows_.push_back(Row{config});

	auto *layout = new QVBoxLayout(this);
	layout->setContentsMargins(0, 0, 0, 0);
	if (!createPage())
		layout->addWidget(makeBrowserMissingNotice(this));

	connect(&streams_, &ExtraStreams::stateChanged, this, &MultistreamDock::onExtraState);

	streamingActive_ = obs_frontend_streaming_active();
	mainStreamUp_ = streamingActive_;
	refreshMainService();
	startTimers();

	obs_frontend_add_event_callback(frontendCallback, this);
	if (!connectStreamingStopped(static_cast<QObject *>(obs_frontend_get_main_window()), this))
		obs_log(LOG_WARNING, "Can't tell when a stream fails to start in this version of OBS");
}

void MultistreamDock::startTimers()
{
	auto *mainServiceTimer = new QTimer(this);
	// A hidden dock has nobody to show the result to, so it skips the check and showEvent catches up.
	connect(mainServiceTimer, &QTimer::timeout, this, [this] {
		if (isVisible())
			refreshMainService();
	});
	mainServiceTimer->start(MAIN_SERVICE_POLL_MS);

	auto *statsTimer = new QTimer(this);
	connect(statsTimer, &QTimer::timeout, this, [this] {
		if (!streamingActive_ || !isVisible())
			return;
		for (Row &row : rows_)
			if (row.state == ExtraStreams::State::Live)
				row.stats = streams_.stats(row.config.id);
		pushState();
	});
	statsTimer->start(STATS_POLL_MS);
}

MultistreamDock::~MultistreamDock()
{
	obs_frontend_remove_event_callback(frontendCallback, this);
}

void MultistreamDock::onObsExit()
{
	page_.close();
	for (QTimer *timer : findChildren<QTimer *>(Qt::FindDirectChildrenOnly))
		timer->stop();
	// Last, because Qt keeps running meanwhile.
	finishStarting(findChildren<BrowserStart *>(Qt::FindDirectChildrenOnly), BROWSER_START_MAX_MS);
}

bool MultistreamDock::createPage()
{
	// Kept for the life of OBS, as OBS keeps its own: the browser widgets come from it.
	static QCef *cef = obs_browser_init_panel();
	if (!cef)
		return false;

	char *path = obs_module_file("dock/index.html");
	if (!path) {
		obs_log(LOG_WARNING, "The dock page (data/dock/index.html) is missing from the plugin");
		return false;
	}
	// Always the bundled page on disk: it is never loaded from the network.
	pageFile_ = absolutePageFile(QString::fromUtf8(path));
	bfree(path);

	// Safe to call more than once. Browser start-up finishes in the background; waiting for it here
	// could block the UI thread CEF itself needs on some platforms, so check back until it's ready.
	cef->init_browser();
	auto *waitTimer = new QTimer(this);
	connect(waitTimer, &QTimer::timeout, this, [this, waitTimer] {
		if (!cef->initialized())
			return;
		waitTimer->deleteLater();

		QCefWidget *panel = cef->create_widget(this, pageUrlString(pageFile_), nullptr);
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

void MultistreamDock::onPageUrl(const QString &url)
{
	if (page_.isClosed())
		return;
	// The page has no links of its own, so anywhere else got there by accident: go back. CEF reports
	// the address percent-encoded, so compare files, not strings.
	const QUrl current(url);
	if (current.isEmpty() || current.scheme() == QLatin1String("about"))
		return;
	if (current.isLocalFile() && QFileInfo(current.toLocalFile()) == QFileInfo(pageFile_))
		return;
	page_.setReady(false);
	page_.panel()->setURL(pageUrlString(pageFile_));
}

void MultistreamDock::pushState()
{
	if (!page_.isReady())
		return;

	QJsonArray platforms;
	for (const Row &row : rows_) {
		const bool configured = row.config.isConfigured();
		platforms.append(QJsonObject{
			{"id", row.config.id},
			{"name", row.config.name},
			{"enabled", configured && row.config.enabled},
			{"configured", configured},
			{"locked", row.config.locked},
			{"needsServer", !row.config.hasDefaultServer()},
			{"state", stateName(streamingActive_ ? row.state : ExtraStreams::State::Idle)},
			{"message", row.message},
			{"kbps", row.stats.kbps},
			{"dropped", row.stats.dropped},
			{"total", row.stats.total},
		});
	}

	const QJsonObject state{
		{"streaming", streamingActive_},
		{"main",
		 QJsonObject{
			 {"platformId", main_.platformId.isEmpty() ? QJsonValue() : QJsonValue(main_.platformId)},
			 {"displayName", main_.displayName},
		 }},
		{"platforms", platforms},
	};
	page_.send(QJsonObject{{"type", "state"}, {"state", state}});
}

void MultistreamDock::onPageTitle(const QString &title)
{
	if (page_.isClosed())
		return;
	// Only the page's own commands; its plain title and anything malformed are ignored.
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
	pushState();
}

MultistreamDock::Row *MultistreamDock::findRow(const QString &id)
{
	for (Row &row : rows_) {
		if (row.config.id == id)
			return &row;
	}
	return nullptr;
}

QString MultistreamDock::handleCommand(const QJsonObject &command)
{
	const QString type = command.value("type").toString();
	if (type == "ready") {
		page_.setReady(true);
		return QString();
	}
	if (type == "setOrder")
		return setOrder(command.value("order").toArray());

	Row *row = findRow(command.value("id").toString());
	if (!row)
		return QStringLiteral("Unknown platform.");

	if (type == "openKeyPage") {
		// keyLink comes from PLATFORMS, never from the page.
		QDesktopServices::openUrl(QUrl(row->config.keyLink));
		return QString();
	}

	const QString refusal = rowRefusal(type, row->isMain, row->config);
	if (!refusal.isEmpty())
		return refusal;

	if (type == "setLocked") {
		row->config.locked = command.value("locked").toBool();
		saveSettings();
		return QString();
	}

	if (type == "setEnabled") {
		if (!row->config.isConfigured())
			return QStringLiteral("Add a stream key first.");
		row->config.enabled = command.value("enabled").toBool();
		saveSettings();
		applyToStream(*row);
		return QString();
	}
	if (type == "save") {
		const QString problem = saveDestination(*row, command);
		if (problem.isEmpty())
			applyToStream(*row);
		return problem;
	}

	return QStringLiteral("Unknown command.");
}

QString MultistreamDock::setOrder(const QJsonArray &order)
{
	QStringList ids;
	for (const QJsonValue &value : order)
		ids.append(value.toString());

	QStringList knownIds;
	for (const Row &row : rows_)
		knownIds.append(row.config.id);
	if (!isCompleteOrder(ids, knownIds))
		return QStringLiteral("Unknown platform.");

	std::vector<Row> reordered;
	for (const QString &id : ids)
		reordered.push_back(*findRow(id));
	rows_ = std::move(reordered);
	saveSettings();
	return QString();
}

QString MultistreamDock::saveDestination(Row &row, const QJsonObject &command)
{
	// A field the page leaves out keeps the saved value; the page never has the saved values.
	DestinationConfig candidate = row.config;
	if (command.contains("streamKey"))
		candidate.streamKey = pastedValue(command.value("streamKey"));
	if (command.contains("serverUrl") && !candidate.hasDefaultServer())
		candidate.serverUrl = pastedValue(command.value("serverUrl"));

	if (!candidate.hasDefaultServer()) {
		const QString problem = Validation::checkServerUrl(candidate.serverUrl);
		if (!problem.isEmpty())
			return problem;
	}
	const QString problem = Validation::checkStreamKey(candidate.streamKey);
	if (!problem.isEmpty())
		return problem;

	// A newly set-up destination starts out switched on, except mid-stream: saving a key shouldn't
	// put the user live somewhere without them flipping the switch.
	if (!row.config.isConfigured())
		candidate.enabled = !streamingActive_;
	row.config = candidate;
	saveSettings();
	return QString();
}

void MultistreamDock::saveSettings()
{
	std::vector<DestinationConfig> configs;
	for (const Row &row : rows_)
		configs.push_back(row.config);
	SettingsStore::save(configs);
}

void MultistreamDock::showEvent(QShowEvent *event)
{
	QWidget::showEvent(event);
	refreshMainService();
}

void MultistreamDock::frontendCallback(enum obs_frontend_event event, void *data)
{
	auto *dock = static_cast<MultistreamDock *>(data);
	// Straight away, not queued: OBS shuts its browser down right after this event.
	if (event == OBS_FRONTEND_EVENT_EXIT)
		dock->onObsExit();
	QMetaObject::invokeMethod(dock, [dock, event] { dock->onFrontendEvent(event); }, Qt::QueuedConnection);
}

void MultistreamDock::refreshMainService()
{
	// The main service can't change mid-stream.
	if (streamingActive_)
		return;

	const MainService latest = readMainService();
	if (latest.signature == main_.signature)
		return;

	main_ = latest;
	for (Row &row : rows_)
		row.isMain = !main_.platformId.isEmpty() && row.config.id == main_.platformId;
	pushState();
}

void MultistreamDock::setMainState(ExtraStreams::State state)
{
	for (Row &row : rows_) {
		if (row.isMain) {
			row.state = state;
			row.message.clear();
		}
	}
}

void MultistreamDock::startExtras()
{
	std::vector<DestinationConfig> targets;
	for (Row &row : rows_) {
		if (row.isMain || !shouldStream(row.config))
			continue;
		row.state = ExtraStreams::State::Connecting;
		targets.push_back(row.config);
	}

	if (!targets.empty())
		streams_.start(targets);
}

// Brings a row's output in line with its settings while the main stream is up, restarting a running
// one so it picks up a new key.
void MultistreamDock::applyToStream(Row &row)
{
	if (!mainStreamUp_)
		return;

	streams_.remove(row.config.id);
	row.state = ExtraStreams::State::Idle;
	row.message.clear();
	row.stats = {};
	if (shouldStream(row.config)) {
		row.state = ExtraStreams::State::Connecting;
		streams_.start({row.config});
	}
}

void MultistreamDock::onFrontendEvent(int event)
{
	switch (event) {
	case OBS_FRONTEND_EVENT_STREAMING_STARTING:
		// Settle which row is the main one before locking in the streaming state.
		refreshMainService();
		streamingActive_ = true;
		setMainState(ExtraStreams::State::Connecting);
		pushState();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STARTED:
		mainStreamUp_ = true;
		setMainState(ExtraStreams::State::Live);
		startExtras();
		pushState();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STOPPING:
		mainStreamUp_ = false;
		streams_.stop();
		break;
	case OBS_FRONTEND_EVENT_STREAMING_STOPPED:
		endStream();
		break;
	case OBS_FRONTEND_EVENT_PROFILE_CHANGED:
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
		refreshMainService();
		break;
	case OBS_FRONTEND_EVENT_EXIT:
		streams_.stop();
		streams_.release();
		break;
	default:
		break;
	}
}

void MultistreamDock::onStreamingStopped(bool withDelay)
{
	// With a delay, OBS is still sending; STREAMING_STOPPED follows when it is done.
	if (!withDelay)
		endStream();
}

// Runs twice for a stream that did start, so it must be safe to repeat.
void MultistreamDock::endStream()
{
	streams_.release();
	mainStreamUp_ = false;
	streamingActive_ = false;
	for (Row &row : rows_) {
		row.state = ExtraStreams::State::Idle;
		row.message.clear();
	}
	main_.signature.clear();
	refreshMainService();
	pushState();
}

void MultistreamDock::onExtraState(const QString &id, ExtraStreams::State state, const QString &message)
{
	Row *row = findRow(id);
	if (!row)
		return;
	row->state = state;
	if (state != ExtraStreams::State::Live)
		row->stats = {};
	// Error text from a remote server could echo back what we sent it.
	row->message = Validation::redact(Validation::redact(message, row->config.streamKey), row->config.serverUrl);
	pushState();
}
