// Checks for the plugin's pure logic: what channel a pasted name or link becomes, and which pages
// that opens. Built as its own program (no OBS needed) and run with ctest; see CLAUDE.md.

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/chat-platforms.hpp"
#include "../src/page-link.hpp"
#include "../src/settings-file.hpp"
#include "../src/youtube-page.hpp"

static int failures = 0;

static void check(bool ok, const char *what, int line)
{
	if (!ok) {
		++failures;
		std::fprintf(stderr, "plugin-tests.cpp:%d: failed: %s\n", line, what);
	}
}
#define CHECK(condition) check((condition), #condition, __LINE__)

// The channel a paste becomes, or "!" when it is refused.
static QString channel(const char *platform, const char *input)
{
	QString problem;
	const QString result = Channels::normalise(QString::fromUtf8(platform), QString::fromUtf8(input), problem);
	return problem.isEmpty() ? result : QStringLiteral("!");
}

static void normalisesYouTube()
{
	CHECK(channel("youtube", "@Foo") == "@Foo");
	CHECK(channel("youtube", "Foo") == "@Foo");
	CHECK(channel("youtube", "  https://www.youtube.com/@Foo  ") == "@Foo");
	CHECK(channel("youtube", "https://m.youtube.com/@Foo/live") == "@Foo");
	CHECK(channel("youtube", "youtube.com/@Foo?si=abc") == "@Foo");
	CHECK(channel("youtube", "https://youtube.com/channel/UCabcdefghijklmnopqrstuv") ==
	      "channel/UCabcdefghijklmnopqrstuv");
	CHECK(channel("youtube", "youtube.com/channel/UCabcdefghijklmnopqrstuv/videos") ==
	      "channel/UCabcdefghijklmnopqrstuv");
	// Other kinds of link would turn into the wrong handle, so they are refused.
	CHECK(channel("youtube", "https://youtube.com/user/Foo") == "!");
	CHECK(channel("youtube", "youtube.com/watch?v=dQw4w9WgXcQ") == "!");
	CHECK(channel("youtube", "youtube.com/Foo/videos") == "!");
	CHECK(channel("youtube", "channel/UCtooShort") == "!");
	CHECK(channel("youtube", "@ab") == "!");
	CHECK(channel("youtube", "") == "!");
	CHECK(channel("youtube", QString(201, 'a').toUtf8().constData()) == "!");
}

static void normalisesTwitchAndKick()
{
	CHECK(channel("twitch", "SomeStreamer") == "SomeStreamer");
	CHECK(channel("twitch", "https://www.twitch.tv/SomeStreamer/videos?filter=all") == "SomeStreamer");
	CHECK(channel("twitch", "some-streamer") == "!");
	CHECK(channel("twitch", "ab") == "!");
	CHECK(channel("kick", "https://kick.com/some-streamer") == "some-streamer");
	CHECK(channel("kick", "some streamer") == "!");
}

static void buildsPageUrls()
{
	ChatConfig twitch{"twitch", "Twitch", "SomeStreamer"};
	CHECK(Channels::chatUrl(twitch) == "https://www.twitch.tv/popout/somestreamer/chat?popout=");
	CHECK(Channels::channelPageUrl(twitch) == "https://www.twitch.tv/somestreamer");

	ChatConfig kick{"kick", "Kick", "Some-Streamer"};
	CHECK(Channels::chatUrl(kick) == "https://kick.com/popout/some-streamer/chat");

	// YouTube's chat needs the live video; its channel page keeps the handle's capitals.
	ChatConfig youtube{"youtube", "YouTube", "@Foo"};
	CHECK(Channels::chatUrl(youtube).isEmpty());
	CHECK(Channels::chatUrl(youtube, "dQw4w9WgXcQ") ==
	      "https://www.youtube.com/live_chat?is_popout=1&v=dQw4w9WgXcQ");
	CHECK(Channels::channelPageUrl(youtube) == "https://www.youtube.com/@Foo");

	ChatConfig byId{"youtube", "YouTube", "channel/UCabcdefghijklmnopqrstuv"};
	CHECK(Channels::displayName(byId) == "UCabcdefghijklmnopqrstuv");
}

static std::vector<ChatConfig> freshChats()
{
	std::vector<ChatConfig> chats;
	for (const Platform &platform : PLATFORMS)
		chats.push_back(ChatConfig{platform.id, platform.name});
	return chats;
}

static void writeFile(const QString &path, const QByteArray &bytes)
{
	QFile file(path);
	if (file.open(QIODevice::WriteOnly))
		file.write(bytes);
}

static void savesAndLoadsChatSettings()
{
	QTemporaryDir dir;
	const QString path = dir.filePath("sub/chats.json");

	// The user's order is Kick, YouTube, Twitch.
	std::vector<ChatConfig> saved = freshChats();
	std::swap(saved[0], saved[2]);
	saved[0].channel = "somekick";
	saved[0].enabled = true;
	saved[1].channel = "@Foo";
	saved[1].locked = true;
	CHECK(SettingsFile::save(saved, {"youtube", "side"}, path));

	std::vector<ChatConfig> loaded = freshChats();
	const SettingsFile::DockSettings settings = SettingsFile::load(loaded, path);
	CHECK(loaded.size() == 3);
	CHECK(loaded[0].id == "kick" && loaded[1].id == "youtube" && loaded[2].id == "twitch");
	CHECK(loaded[0].channel == "somekick" && loaded[0].enabled && !loaded[0].locked);
	CHECK(loaded[1].channel == "@Foo" && loaded[1].locked && !loaded[1].enabled);
	CHECK(loaded[2].channel.isEmpty());
	CHECK(loaded[2].name == "Twitch");
	CHECK(settings.activeId == "youtube" && settings.layout == "side");

	// A path that can't be written reports failure.
	CHECK(!SettingsFile::save(saved, {}, dir.filePath("sub/chats.json/inside.json")));
}

static void loadsOddChatSettingsFiles()
{
	QTemporaryDir dir;
	const QString path = dir.filePath("chats.json");

	// No file: the defaults.
	std::vector<ChatConfig> chats = freshChats();
	SettingsFile::DockSettings settings = SettingsFile::load(chats, path);
	CHECK(chats[0].id == "twitch" && settings.layout == "tabs" && settings.activeId.isEmpty());

	writeFile(path, "not json {{{");
	chats = freshChats();
	settings = SettingsFile::load(chats, path);
	CHECK(chats.size() == 3 && chats[0].id == "twitch" && settings.layout == "tabs");

	writeFile(path, QByteArray(100 * 1024, ' '));
	chats = freshChats();
	CHECK(SettingsFile::load(chats, path).layout == "tabs" && chats.size() == 3);

	// A hand-edited file: unknown ids dropped, a bad channel cleared and so never switched on, an
	// unknown layout ignored, and chats the file leaves out keep their place after the saved ones.
	const QJsonArray entries{
		QJsonObject{{"id", "nope"}, {"channel", "x"}, {"enabled", true}},
		QJsonObject{{"id", "kick"}, {"channel", "has space!"}, {"enabled", true}},
		QJsonObject{{"id", "twitch"}, {"channel", "SomeName"}, {"enabled", true}},
	};
	writeFile(
		path,
		QJsonDocument(QJsonObject{{"chats", entries}, {"layout", "diagonal"}, {"active", "twitch"}}).toJson());
	chats = freshChats();
	settings = SettingsFile::load(chats, path);
	CHECK(chats.size() == 3);
	CHECK(chats[0].id == "kick" && chats[1].id == "twitch" && chats[2].id == "youtube");
	CHECK(chats[0].channel.isEmpty() && !chats[0].enabled);
	CHECK(chats[1].enabled && chats[1].channel == "SomeName");
	CHECK(settings.layout == "tabs" && settings.activeId == "twitch");

	// Switched on in the file but with no channel: stays off.
	writeFile(path,
		  QJsonDocument(QJsonObject{{"chats", QJsonArray{QJsonObject{{"id", "twitch"}, {"enabled", true}}}}})
			  .toJson());
	chats = freshChats();
	SettingsFile::load(chats, path);
	CHECK(!chats[0].enabled);
}

static void checksLayouts()
{
	CHECK(SettingsFile::isLayout("tabs") && SettingsFile::isLayout("stacked") && SettingsFile::isLayout("side"));
	CHECK(!SettingsFile::isLayout("") && !SettingsFile::isLayout("Tabs") && !SettingsFile::isLayout("grid"));
}

static QString liveVideo(const char *page)
{
	return YouTubePage::liveVideoId(QString::fromUtf8(page)).value_or(QStringLiteral("!"));
}

static void readsYouTubeLivePages()
{
	const char *canonical = "<link rel=\"canonical\" href=\"https://www.youtube.com/watch?v=abcdefghijk\">";
	const char *onAir = "\"liveBroadcastDetails\":{\"isLiveNow\":true}";
	const QString both = QStringLiteral("%1 %2").arg(canonical, onAir);

	CHECK(liveVideo(both.toUtf8().constData()) == "abcdefghijk");
	// The channel's own page: no watch link.
	CHECK(liveVideo("<link rel=\"canonical\" href=\"https://www.youtube.com/@Foo\">") == "!");
	// A scheduled or ended stream has the watch link but isn't on air.
	CHECK(liveVideo(canonical) == "!");
	CHECK(liveVideo("<link rel=\"canonical\" href=\"https://www.youtube.com/watch?v=abcdefghijk\"> "
			"\"liveBroadcastDetails\":{\"isLiveNow\":false}") == "!");
	// A video id that isn't 11 characters is not trusted.
	CHECK(liveVideo("<link rel=\"canonical\" href=\"https://www.youtube.com/watch?v=short\"> "
			"\"liveBroadcastDetails\":{\"isLiveNow\":true}") == "!");
	CHECK(liveVideo("") == "!");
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

int main()
{
	sendsToAnOpenPage();
	neverTouchesThePageOnceClosed();
	normalisesYouTube();
	normalisesTwitchAndKick();
	buildsPageUrls();
	readsYouTubeLivePages();
	savesAndLoadsChatSettings();
	loadsOddChatSettingsFiles();
	checksLayouts();
	if (failures == 0)
		std::printf("All plugin checks passed.\n");
	return failures == 0 ? 0 : 1;
}
