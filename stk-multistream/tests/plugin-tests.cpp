// Checks for the plugin's pure logic: what decides which streams start and what may be saved.
// Built as its own program (no OBS needed) and run with ctest; see CLAUDE.md.

#include <QCoreApplication>
#include <QEvent>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTimer>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#include "../src/destination-config.hpp"
#include "../src/main-service.hpp"
#include "../src/browser-start.hpp"
#include "../src/page-file.hpp"
#include "../src/page-link.hpp"
#include "../src/secret-store.hpp"
#include "../src/settings-file.hpp"
#include "../src/stream-stats.hpp"
#include "../src/streaming-stopped.hpp"

static int failures = 0;

static void check(bool ok, const char *what, int line)
{
	if (!ok) {
		++failures;
		std::fprintf(stderr, "plugin-tests.cpp:%d: failed: %s\n", line, what);
	}
}
#define CHECK(condition) check((condition), #condition, __LINE__)

static void detectsMainPlatform()
{
	// Picked from OBS's own service list: known by name, whatever its server.
	CHECK(detectPlatform("rtmp_common", "Twitch", "auto") == "twitch");
	CHECK(detectPlatform("rtmp_common", "YouTube - RTMPS", "rtmps://a.rtmps.youtube.com:443/live2") == "youtube");
	CHECK(detectPlatform("rtmp_common", "YouTube - HLS", "https://a.upload.youtube.com/http_upload_hls") ==
	      "youtube");
	// Amazon IVS shares Twitch's servers and Whowatch shares Kick's; neither is one of ours.
	CHECK(detectPlatform("rtmp_common", "Amazon IVS", "rtmps://aps30.contribute.live-video.net:443/app/").isEmpty());
	CHECK(detectPlatform("rtmp_common", "Whowatch", "rtmps://ingest.global-contribute.live-video.net:443/app")
		      .isEmpty());

	// A custom server: known by its address.
	CHECK(detectPlatform("rtmp_custom", "", "rtmp://sea02.contribute.live-video.net/app") == "twitch");
	CHECK(detectPlatform("rtmp_custom", "", "rtmp://live.twitch.tv/app") == "twitch");
	CHECK(detectPlatform("rtmp_custom", "", "rtmps://fa723fc1b171.global-contribute.live-video.net/app") == "kick");
	CHECK(detectPlatform("rtmp_custom", "", "rtmps://a.rtmps.youtube.com:443/live2") == "youtube");
	CHECK(detectPlatform("rtmp_custom", "", "rtmp://example.com/live").isEmpty());
	CHECK(detectPlatform("rtmp_custom", "", "").isEmpty());
}

static void checksStreamKeys()
{
	CHECK(Validation::checkStreamKey("live_123_abcDEF").isEmpty());
	CHECK(!Validation::checkStreamKey("").isEmpty());
	CHECK(!Validation::checkStreamKey(QString(Validation::MAX_KEY_LENGTH + 1, 'a')).isEmpty());
	// Spaces and control characters could add options to the RTMP connection string.
	CHECK(!Validation::checkStreamKey("abc live=1").isEmpty());
	CHECK(!Validation::checkStreamKey("abc\n").isEmpty());
	CHECK(!Validation::checkStreamKey(QStringLiteral("abcé")).isEmpty());
}

static void checksServerUrls()
{
	CHECK(Validation::checkServerUrl("rtmps://fa723fc1b171.global-contribute.live-video.net/app").isEmpty());
	CHECK(Validation::checkServerUrl("RTMP://example.com/live").isEmpty());
	CHECK(!Validation::checkServerUrl("").isEmpty());
	CHECK(!Validation::checkServerUrl("https://example.com/live").isEmpty());
	CHECK(!Validation::checkServerUrl("rtmp://").isEmpty());
	CHECK(!Validation::checkServerUrl("rtmp://example.com/live app").isEmpty());
}

static void redactsSecrets()
{
	CHECK(Validation::redact("bad key live_123 rejected", "live_123") == "bad key *** rejected");
	CHECK(Validation::redact("nothing secret", "") == "nothing secret");
	CHECK(Validation::redact(QString(500, 'x'), "").size() == 300);
}

static void computesBitrate()
{
	// 750,000 bytes in 1,000 ms is 6,000 kbit/s.
	CHECK(bitrateKbps(0, 750000, 1000) == 6000.0);
	CHECK(bitrateKbps(1000, 1000, 2000) == 0.0);
	CHECK(bitrateKbps(0, 1000, 0) == 0.0);
	CHECK(bitrateKbps(0, 1000, -5) == 0.0);
	// The counter went backwards: the output restarted.
	CHECK(bitrateKbps(5000, 100, 1000) == 0.0);
}

static std::vector<DestinationConfig> freshConfigs()
{
	std::vector<DestinationConfig> configs;
	for (const Platform &platform : PLATFORMS)
		configs.push_back(makeDestination(platform));
	return configs;
}

static QString readAll(const QString &path)
{
	QFile file(path);
	return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

static void writeAll(const QString &path, const QByteArray &bytes)
{
	QFile file(path);
	if (file.open(QIODevice::WriteOnly))
		file.write(bytes);
}

static void protectsSecrets()
{
	QString plain;
	CHECK(SecretStore::protect("").isEmpty());
	CHECK(SecretStore::unprotect("", plain) == SecretStore::Result::Ok && plain.isEmpty());

	const QString stored = SecretStore::protect("live_123_secret");
	CHECK(SecretStore::unprotect(stored, plain) == SecretStore::Result::Ok);
	CHECK(plain == "live_123_secret");

	if (SecretStore::isEncrypted()) {
		CHECK(!stored.contains("live_123_secret"));
		CHECK(SecretStore::unprotect("live_old_plaintext", plain) == SecretStore::Result::Legacy);
		CHECK(plain == "live_old_plaintext");
		CHECK(SecretStore::unprotect("dpapi:", plain) == SecretStore::Result::Failed && plain.isEmpty());
		CHECK(SecretStore::unprotect("dpapi:bm90IGEgYmxvYg==", plain) == SecretStore::Result::Failed);
		CHECK(plain.isEmpty());
	}
}

static void savesAndLoadsSettings()
{
	QTemporaryDir dir;
	CHECK(dir.isValid());
	const QString path = dir.filePath("sub/destinations.json");
	QStringList warnings;
	const auto warn = [&](const QString &m) {
		warnings << m;
	};

	std::vector<DestinationConfig> saved = freshConfigs();
	// The user's order: Kick, Twitch, YouTube.
	std::swap(saved[0], saved[2]);
	std::swap(saved[1], saved[2]);
	saved[0].enabled = true;
	saved[0].serverUrl = "rtmps://example.contribute.live-video.net/app";
	saved[0].streamKey = "kick_key_1";
	saved[1].locked = true;
	saved[1].streamKey = "live_twitch_2";
	SettingsFile::save(saved, path, warn);
	CHECK(warnings.isEmpty());

	// A key never lands on disk in the clear when this platform encrypts.
	const QString onDisk = readAll(path);
	CHECK(!onDisk.isEmpty());
	if (SecretStore::isEncrypted())
		CHECK(!onDisk.contains("kick_key_1") && !onDisk.contains("live_twitch_2"));

	std::vector<DestinationConfig> loaded = freshConfigs();
	CHECK(!SettingsFile::load(loaded, path, warn));
	CHECK(loaded.size() == 3);
	CHECK(loaded[0].id == "kick" && loaded[1].id == "twitch" && loaded[2].id == "youtube");
	CHECK(loaded[0].enabled && !loaded[1].enabled);
	CHECK(loaded[1].locked && !loaded[0].locked);
	CHECK(loaded[0].serverUrl == "rtmps://example.contribute.live-video.net/app");
	CHECK(loaded[0].streamKey == "kick_key_1" && loaded[1].streamKey == "live_twitch_2");
	CHECK(loaded[2].streamKey.isEmpty());
	CHECK(loaded[1].name == "Twitch" && loaded[1].defaultServer == "rtmp://live.twitch.tv/app");
	CHECK(warnings.isEmpty());
}

static void loadsOddSettingsFiles()
{
	QTemporaryDir dir;
	const QString path = dir.filePath("destinations.json");
	const auto warn = [](const QString &) {
	};

	// No file: nothing changes.
	std::vector<DestinationConfig> configs = freshConfigs();
	CHECK(!SettingsFile::load(configs, path, warn));
	CHECK(configs[0].id == "twitch" && !configs[0].enabled);

	// Garbage, and a file too large to be ours, are ignored with the order kept.
	writeAll(path, "not json {{{");
	configs = freshConfigs();
	CHECK(!SettingsFile::load(configs, path, warn));
	CHECK(configs.size() == 3 && configs[0].id == "twitch");
	writeAll(path, QByteArray(100 * 1024, ' '));
	CHECK(!SettingsFile::load(configs, path, warn));
	CHECK(configs.size() == 3);

	// Unknown ids are dropped, ids missing from the file follow the saved ones, long fields are cut.
	const QJsonArray entries{
		QJsonObject{{"id", "nope"}, {"enabled", true}},
		QJsonObject{{"id", "youtube"}, {"enabled", true}, {"serverUrl", QString(5000, 'a')}},
	};
	writeAll(path, QJsonDocument(QJsonObject{{"destinations", entries}}).toJson());
	configs = freshConfigs();
	SettingsFile::load(configs, path, warn);
	CHECK(configs.size() == 3);
	CHECK(configs[0].id == "youtube" && configs[0].enabled);
	CHECK(configs[0].serverUrl.size() == 2048);
	CHECK(configs[1].id == "twitch" && configs[2].id == "kick");
}

static void flagsPlaintextKeysForResave()
{
	if (!SecretStore::isEncrypted())
		return;
	QTemporaryDir dir;
	const QString path = dir.filePath("destinations.json");
	const QStringList warnings;
	QStringList seen;
	const auto warn = [&](const QString &m) {
		seen << m;
	};

	const QJsonArray legacy{QJsonObject{{"id", "twitch"}, {"streamKey", "live_old_plaintext"}}};
	writeAll(path, QJsonDocument(QJsonObject{{"destinations", legacy}}).toJson());
	std::vector<DestinationConfig> configs = freshConfigs();
	CHECK(SettingsFile::load(configs, path, warn));
	CHECK(configs[0].streamKey == "live_old_plaintext");

	// Saving again encrypts it, and then nothing more needs resaving.
	SettingsFile::save(configs, path, warn);
	CHECK(!readAll(path).contains("live_old_plaintext"));
	configs = freshConfigs();
	CHECK(!SettingsFile::load(configs, path, warn));
	CHECK(configs[0].streamKey == "live_old_plaintext");

	// A key that can't be decrypted is dropped with a warning that never contains the key.
	const QJsonArray broken{QJsonObject{{"id", "twitch"}, {"streamKey", "dpapi:AAAA"}}};
	writeAll(path, QJsonDocument(QJsonObject{{"destinations", broken}}).toJson());
	configs = freshConfigs();
	seen.clear();
	SettingsFile::load(configs, path, warn);
	CHECK(configs[0].streamKey.isEmpty());
	CHECK(seen.size() == 1 && seen[0].contains("twitch") && !seen[0].contains("AAAA"));
}

static void checksPlatformOrder()
{
	const QStringList known{"twitch", "youtube", "kick"};
	CHECK(isCompleteOrder({"twitch", "youtube", "kick"}, known));
	CHECK(isCompleteOrder({"kick", "twitch", "youtube"}, known));
	CHECK(!isCompleteOrder({}, known));
	CHECK(!isCompleteOrder({"twitch", "youtube"}, known));
	CHECK(!isCompleteOrder({"twitch", "youtube", "kick", "kick"}, known));
	CHECK(!isCompleteOrder({"twitch", "twitch", "kick"}, known));
	CHECK(!isCompleteOrder({"twitch", "youtube", "mixer"}, known));
	CHECK(!isCompleteOrder({"twitch", "youtube", ""}, known));
}

static void knowsWhenConfigured()
{
	DestinationConfig twitch;
	twitch.defaultServer = "rtmp://live.twitch.tv/app";
	CHECK(!twitch.isConfigured());
	twitch.streamKey = "live_123";
	CHECK(twitch.isConfigured());

	// Kick has no default server, so it needs a valid one of its own.
	DestinationConfig kick;
	kick.streamKey = "sk_123";
	CHECK(!kick.isConfigured());
	kick.serverUrl = "rtmps://fa723fc1b171.global-contribute.live-video.net/app";
	CHECK(kick.isConfigured());
	// A hand-edited settings file can't sneak in a bad key.
	kick.streamKey = "sk 123";
	CHECK(!kick.isConfigured());
}

static void onlyTheLockGuardsARow()
{
	DestinationConfig config = makeDestination(PLATFORMS[0]);
	CHECK(rowRefusal("setEnabled", false, config).isEmpty());
	CHECK(rowRefusal("save", false, config).isEmpty());
	CHECK(!rowRefusal("setLocked", true, config).isEmpty());

	config.locked = true;
	CHECK(rowRefusal("setLocked", false, config).isEmpty());
	CHECK(!rowRefusal("setEnabled", false, config).isEmpty());
	CHECK(!rowRefusal("save", false, config).isEmpty());
}

static void streamsOnlySwitchedOnDestinations()
{
	DestinationConfig config = makeDestination(PLATFORMS[0]);
	config.enabled = true;
	CHECK(!shouldStream(config));
	config.streamKey = "abc123";
	CHECK(shouldStream(config));
	config.enabled = false;
	CHECK(!shouldStream(config));
}

// Stands in for OBS's browser panel, which crashes OBS when it is used after OBS has shut it down.
struct FakePanel {
	std::vector<std::string> scripts;
	void executeJavaScript(const std::string &script) { scripts.push_back(script); }
};

static void sendsToAnOpenPage()
{
	FakePanel panel;
	PageLink<FakePanel> page;
	page.send({{"type", "early"}});
	page.setReady(true);
	CHECK(!page.isReady());

	page.attach(&panel);
	CHECK(page.panel() == &panel && !page.isReady());
	page.setReady(true);
	CHECK(page.isReady());
	page.send({{"type", "state"}});
	CHECK(panel.scripts ==
	      std::vector<std::string>{"window.stkReceive && window.stkReceive({\"type\":\"state\"});"});

	page.setReady(false);
	CHECK(!page.isReady());
}

static void neverTouchesThePageOnceClosed()
{
	FakePanel panel;
	PageLink<FakePanel> page;
	page.attach(&panel);
	page.setReady(true);
	CHECK(!page.isClosed());

	page.close();
	CHECK(page.isClosed() && !page.isReady() && !page.panel());
	page.send({{"type", "state"}});
	CHECK(panel.scripts.empty());

	// Nothing that arrives late may open it again: the browser starting up, or the page's "ready".
	page.attach(&panel);
	page.setReady(true);
	page.send({{"type", "state"}});
	CHECK(!page.isReady() && !page.panel() && panel.scripts.empty());
}

static void findsThePageInPortableObs()
{
	const QString page = absolutePageFile("../../plugins/stk/data/dock/index.html");
	CHECK(QDir::isAbsolutePath(page) && !page.contains(".."));
	CHECK(page ==
	      QDir(QDir::cleanPath(QDir::currentPath() + "/../..")).filePath("plugins/stk/data/dock/index.html"));
	// An installed OBS already gives the whole path.
	const QString installed = QDir::rootPath() + "OBS Data/dock/index.html";
	CHECK(absolutePageFile(installed) == installed);
}

// A browser panel, as far as BrowserStart sees one.
class FakeBrowser : public QObject {
	Q_OBJECT
signals:
	void urlChanged(const QString &url);
};

static void showTo(QObject &panel)
{
	QEvent shown(QEvent::Show);
	QCoreApplication::sendEvent(&panel, &shown);
}

static void waitsForStartingBrowsers()
{
	FakeBrowser hidden;
	BrowserStart never(&hidden, nullptr);
	CHECK(!never.isPending()); // its browser only starts once it is shown

	FakeBrowser browser;
	BrowserStart start(&browser, nullptr);
	showTo(browser);
	CHECK(start.isPending());
	finishStarting({&never, &start}, 20);
	CHECK(start.isPending()); // gives up rather than hang

	// As the real one does, the browser starts from a timer and reports back from another thread.
	std::thread browserThread;
	QTimer::singleShot(20, &browser, [&] {
		browserThread = std::thread([&] { emit browser.urlChanged("file:///dock/index.html"); });
	});
	finishStarting({&never, &start}, 2000);
	CHECK(!start.isPending());
	CHECK(browserThread.joinable());
	if (browserThread.joinable())
		browserThread.join();
}

// OBS's main window and the dock, as far as connectStreamingStopped sees them.
class FakeMainWindow : public QObject {
	Q_OBJECT
signals:
	void StreamingStopped(bool withDelay = false);
};
class FakeDock : public QObject {
	Q_OBJECT
public:
	std::vector<bool> stops;
private slots:
	void onStreamingStopped(bool withDelay) { stops.push_back(withDelay); }
};

static void hearsAboutStreamsThatNeverStarted()
{
	FakeMainWindow window;
	FakeDock dock;
	CHECK(connectStreamingStopped(&window, &dock));
	emit window.StreamingStopped();
	// Later, so it can't overtake the "starting" event OBS sent first.
	CHECK(dock.stops.empty());
	QCoreApplication::processEvents();
	CHECK(dock.stops == std::vector<bool>{false});
	emit window.StreamingStopped(true);
	QCoreApplication::processEvents();
	CHECK(dock.stops.back());
}

int main(int argc, char *argv[])
{
	QCoreApplication app(argc, argv);
	waitsForStartingBrowsers();
	hearsAboutStreamsThatNeverStarted();
	findsThePageInPortableObs();
	sendsToAnOpenPage();
	neverTouchesThePageOnceClosed();
	detectsMainPlatform();
	checksStreamKeys();
	checksServerUrls();
	redactsSecrets();
	knowsWhenConfigured();
	onlyTheLockGuardsARow();
	streamsOnlySwitchedOnDestinations();
	computesBitrate();
	checksPlatformOrder();
	protectsSecrets();
	savesAndLoadsSettings();
	loadsOddSettingsFiles();
	flagsPlaintextKeysForResave();
	if (failures == 0)
		std::printf("All plugin checks passed.\n");
	return failures == 0 ? 0 : 1;
}

#include "plugin-tests.moc"
