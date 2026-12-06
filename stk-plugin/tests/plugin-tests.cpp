// Checks for the plugin's pure logic, for every dock: which streams start and what may be saved
// (Multistream), what a pasted channel becomes (Chat), and the platform requests and answers (Stream
// Manager's sign-ins and sync). Built as its own program (no OBS needed) and run with ctest; see CLAUDE.md.

#include <cstdio>
#include <cstring>
#include <iterator>

#include <QFile>
#include <QTemporaryDir>

#include "accounts/kick-api.hpp"
#include "accounts/oauth.hpp"
#include "accounts/twitch-api.hpp"
#include "accounts/youtube-api.hpp"
#include "chat/chat-platforms.hpp"
#include "core/http.hpp"
#include "core/migration.hpp"
#include "core/platforms.hpp"
#include "manager/manager-fields.hpp"
#include "multistream/destination-config.hpp"
#include "multistream/main-service.hpp"

static int failures = 0;

static void check(bool ok, const char *what, int line)
{
	if (!ok) {
		++failures;
		std::fprintf(stderr, "plugin-tests.cpp:%d: failed: %s\n", line, what);
	}
}
#define CHECK(condition) check((condition), #condition, __LINE__)

static void listsThePlatformsInOrder()
{
	CHECK(std::size(PLATFORMS) == 3);
	CHECK(std::strcmp(PLATFORMS[0].id, "twitch") == 0);
	CHECK(std::strcmp(PLATFORMS[1].id, "youtube") == 0);
	CHECK(std::strcmp(PLATFORMS[2].id, "kick") == 0);
}

static void everyFieldBelongsToAPlatform()
{
	for (const Field &field : FIELDS) {
		bool known = false;
		for (const Platform &platform : PLATFORMS)
			known = known || std::strcmp(field.platform, platform.id) == 0;
		CHECK(known);
	}
}

static void keepsOnlyKnownFieldsOnce()
{
	// "thumbnail" was a field once; saved forms that still list it drop it.
	CHECK(Fields::sanitise({"bogus", "description", "description", "thumbnail"}) == QStringList({"description"}));
	CHECK(Fields::sanitise({}).isEmpty());
	CHECK(Fields::find("description") != nullptr);
	// Removed: Twitch has no API for it. A saved form that still lists it drops it.
	CHECK(Fields::find("goLiveNotification") == nullptr);
	CHECK(Fields::find("title") == nullptr);
}

static void clipsTextToItsLimit()
{
	CHECK(Fields::clip(QString(200, 'a'), Fields::MAX_TITLE).size() == 140);
	CHECK(Fields::clip("short", Fields::MAX_TITLE) == "short");
}

static void buildsTwitchRequests()
{
	CHECK(TwitchApi::form({{"client_id", "abc"}, {"scopes", "channel:manage:broadcast"}}) ==
	      "client_id=abc&scopes=channel%3Amanage%3Abroadcast");
	CHECK(TwitchApi::percent("Just Chatting & more") == "Just%20Chatting%20%26%20more");
	// Empty values stay as they are on Twitch, so they are left out.
	CHECK(TwitchApi::channelPatch("Hi", "") == R"({"title":"Hi"})");
	CHECK(TwitchApi::channelPatch("", "509658") == R"({"game_id":"509658"})");
}

static void readsTwitchAnswers()
{
	TwitchApi::DeviceCode device;
	CHECK(TwitchApi::parseDevice(R"({"device_code":"d","user_code":"ABCD1234","verification_uri":"https://www.twitch.tv/activate?device-code=ABCD1234","interval":5,"expires_in":1800})", device));
	CHECK(device.userCode == "ABCD1234" && device.interval == 5 && device.expiresIn == 1800);
	// Only Twitch's own page may be opened in the browser.
	CHECK(!TwitchApi::parseDevice(R"({"device_code":"d","user_code":"A","verification_uri":"https://evil.example/activate"})", device));
	CHECK(!TwitchApi::parseDevice(R"({"device_code":"d","user_code":"A","verification_uri":"http://www.twitch.tv/activate"})", device));

	OAuth::Tokens tokens;
	CHECK(OAuth::parseTokens(R"({"access_token":"a","refresh_token":"r"})", tokens, true) && tokens.refresh == "r");
	CHECK(!OAuth::parseTokens(R"({"status":400,"message":"authorization_pending"})", tokens, true));
	// A sign-in (or Twitch's refresh) without a refresh token fails; Kick's and Google's refresh may omit it.
	CHECK(!OAuth::parseTokens(R"({"access_token":"a"})", tokens, true));
	CHECK(OAuth::parseTokens(R"({"access_token":"a"})", tokens, false) && tokens.refresh.isEmpty());
	CHECK(TwitchApi::message(R"({"status":400,"message":"authorization_pending"})") == "authorization_pending");

	CHECK(TwitchApi::first(R"({"data":[{"id":"509658","name":"Just Chatting"}]})", "id") == "509658");
	CHECK(TwitchApi::first(R"({"data":[]})", "id").isEmpty());
	CHECK(TwitchApi::first("not json", "id").isEmpty());
}

static void handlesTheBrowserRedirect()
{
	// Expected value from Node: crypto.createHash('sha256').update(verifier).digest('base64url').
	CHECK(OAuth::challenge("dBjftJeZ4CVP-mJ92K9fCZD-1gsLFmT5OjaSLJ8sqF0") == "KHZ3QJAwVPntICpEdGRQdru3yjNttGD4A5m7wN0H-cY");

	const OAuth::Callback ok = OAuth::parseRequestLine("GET /callback?code=c%2B1&state=s1 HTTP/1.1\r\n");
	CHECK(ok.isCallback && ok.code == "c+1" && ok.state == "s1");
	const OAuth::Callback denied = OAuth::parseRequestLine("GET /callback?error=access_denied&state=s1 HTTP/1.1");
	CHECK(denied.isCallback && denied.code.isEmpty() && denied.error == "access_denied");
	CHECK(!OAuth::parseRequestLine("GET /favicon.ico HTTP/1.1").isCallback);
	CHECK(!OAuth::parseRequestLine("POST /callback?code=c HTTP/1.1").isCallback);
}

static void handlesKickSignIn()
{
	const QString url = KickApi::authorizeUrl("abc", "s1").toString(QUrl::FullyEncoded);
	CHECK(url.startsWith("https://id.kick.com/oauth/authorize?"));
	CHECK(url.contains("redirect_uri=http%3A%2F%2Flocalhost%3A43117%2Fcallback"));
	CHECK(url.contains("scope=user%3Aread%20channel%3Awrite"));
	CHECK(url.contains("code_challenge_method=S256") && url.contains("state=s1"));
}

static void handlesYouTube()
{
	const QString url = YouTubeApi::authorizeUrl("abc", "s1").toString(QUrl::FullyEncoded);
	CHECK(url.startsWith("https://accounts.google.com/o/oauth2/v2/auth?"));
	CHECK(url.contains("redirect_uri=http%3A%2F%2F127.0.0.1%3A43118%2Fcallback"));
	CHECK(url.contains("scope=https%3A%2F%2Fwww.googleapis.com%2Fauth%2Fyoutube&"));
	CHECK(url.contains("access_type=offline") && url.contains("code_challenge=abc"));

	QString id, name;
	CHECK(YouTubeApi::parseChannel(R"({"items":[{"id":"UC1","snippet":{"title":"My Channel"}}]})", id, name));
	CHECK(id == "UC1" && name == "My Channel");
	CHECK(!YouTubeApi::parseChannel(R"({"items":[]})", id, name));

	CHECK(!YouTubeApi::firstBroadcast(R"({"items":[]})"));
	const auto broadcast = YouTubeApi::firstBroadcast(
		R"({"items":[{"id":"b1","snippet":{"title":"Old","description":"Desc","scheduledStartTime":"2026-01-01T00:00:00Z","channelId":"UC1"}}]})");
	CHECK(broadcast && broadcast->id == "b1");
	// The start time and description go back as they were; read-only values like channelId don't.
	CHECK(YouTubeApi::broadcastUpdate(*broadcast, "New", std::nullopt) ==
	      R"({"id":"b1","snippet":{"description":"Desc","scheduledStartTime":"2026-01-01T00:00:00Z","title":"New"}})");
	CHECK(YouTubeApi::broadcastUpdate(*broadcast, "", QString("Mine")) ==
	      R"({"id":"b1","snippet":{"description":"Mine","scheduledStartTime":"2026-01-01T00:00:00Z","title":"Old"}})");

	CHECK(YouTubeApi::message(R"({"error":{"code":403,"message":"Live streaming is not enabled."}})") ==
	      "Live streaming is not enabled.");
	CHECK(YouTubeApi::message(R"({"error":"invalid_grant","error_description":"Token has been expired or revoked."})") ==
	      "Token has been expired or revoked.");
	CHECK(YouTubeApi::message(R"({"error":"invalid_grant"})") == "invalid_grant");
}

static void readsKickAnswers()
{
	QString id, name;
	CHECK(KickApi::parseUser(R"({"data":[{"user_id":123456,"name":"streamer"}],"message":"OK"})", id, name));
	CHECK(id == "123456" && name == "streamer");
	CHECK(!KickApi::parseUser(R"({"data":[]})", id, name));

	OAuth::Tokens tokens;
	CHECK(OAuth::parseTokens(R"({"access_token":"a","refresh_token":"r","expires_in":3600})", tokens, false));
	CHECK(KickApi::message(R"({"message":"Invalid category"})") == "Invalid category");

	const QByteArray categories = R"({"data":[{"id":5,"name":"Valorant Mobile"},{"id":7,"name":"VALORANT"}]})";
	CHECK(KickApi::pickCategory(categories, "valorant") == 7);
	CHECK(KickApi::pickCategory(categories, "Valo") == 5);
	CHECK(KickApi::pickCategory(R"({"data":[]})", "x") == 0);

	CHECK(KickApi::channelPatch("Hi", 0) == R"({"stream_title":"Hi"})");
	CHECK(KickApi::channelPatch("", 7) == R"({"category_id":7})");
}

static void signsOutOnlyWhenTheTokenIsRefused()
{
	// A revoked or expired refresh token: the saved sign-in is dropped.
	CHECK(Http::signedOut(400) && Http::signedOut(401));
	// The platform having trouble, or no answer at all: the token is kept for the next try.
	CHECK(!Http::signedOut(500) && !Http::signedOut(503) && !Http::signedOut(429) && !Http::signedOut(0));
	CHECK(!Http::signedOut(200));
}

// Multistream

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

// Chat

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
	CHECK(Channels::chatUrl(youtube, "dQw4w9WgXcQ") == "https://www.youtube.com/live_chat?is_popout=1&v=dQw4w9WgXcQ");
	CHECK(Channels::channelPageUrl(youtube) == "https://www.youtube.com/@Foo");

	ChatConfig byId{"youtube", "YouTube", "channel/UCabcdefghijklmnopqrstuv"};
	CHECK(Channels::displayName(byId) == "UCabcdefghijklmnopqrstuv");
}

// Migration

static void writeFile(const QString &path, const char *text)
{
	QDir().mkpath(QFileInfo(path).absolutePath());
	QFile file(path);
	if (file.open(QIODevice::WriteOnly))
		file.write(text);
}

static QByteArray readFile(const QString &path)
{
	QFile file(path);
	return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

static void bringsOverOldSettingsOnce()
{
	QTemporaryDir configs; // stands in for OBS's plugin_config/
	const QString ours = configs.filePath("stk");
	writeFile(configs.filePath("stk-chat/chats.json"), "old chats");
	writeFile(configs.filePath("stk-stream-manager/accounts.json"), "old accounts");
	writeFile(ours + "/accounts.json", "new accounts");

	// Copied only where STK has no file of its own; nothing to copy for Multistream.
	CHECK(Migration::copyOldSettings(ours).size() == 1);
	CHECK(readFile(ours + "/chats.json") == "old chats");
	CHECK(readFile(ours + "/accounts.json") == "new accounts");
	CHECK(!QFile::exists(ours + "/destinations.json"));
	// Copied, not moved, and a second start copies nothing.
	CHECK(QFile::exists(configs.filePath("stk-chat/chats.json")));
	CHECK(Migration::copyOldSettings(ours).isEmpty());
}

int main()
{
	bringsOverOldSettingsOnce();
	detectsMainPlatform();
	checksStreamKeys();
	checksServerUrls();
	redactsSecrets();
	knowsWhenConfigured();
	normalisesYouTube();
	normalisesTwitchAndKick();
	buildsPageUrls();
	signsOutOnlyWhenTheTokenIsRefused();
	listsThePlatformsInOrder();
	everyFieldBelongsToAPlatform();
	keepsOnlyKnownFieldsOnce();
	clipsTextToItsLimit();
	buildsTwitchRequests();
	readsTwitchAnswers();
	handlesTheBrowserRedirect();
	handlesKickSignIn();
	readsKickAnswers();
	handlesYouTube();
	if (failures == 0)
		std::printf("All plugin checks passed.\n");
	return failures == 0 ? 0 : 1;
}
