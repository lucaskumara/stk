// Checks for the plugin's pure logic. Built as its own program (no OBS needed) and run with ctest;
// see CLAUDE.md.

#include <cstdio>
#include <cstring>
#include <iterator>

#include "../src/manager-fields.hpp"
#include "../src/manager-platforms.hpp"
#include "../src/http.hpp"
#include "../src/kick-api.hpp"
#include "../src/oauth.hpp"
#include "../src/twitch-api.hpp"
#include "../src/youtube-api.hpp"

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

	TwitchApi::Tokens tokens;
	CHECK(TwitchApi::parseTokens(R"({"access_token":"a","refresh_token":"r"})", tokens) && tokens.refresh == "r");
	CHECK(!TwitchApi::parseTokens(R"({"status":400,"message":"authorization_pending"})", tokens));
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

	KickApi::Tokens tokens;
	CHECK(KickApi::parseTokens(R"({"access_token":"a","refresh_token":"r","expires_in":3600})", tokens));
	CHECK(KickApi::parseTokens(R"({"access_token":"a"})", tokens) && tokens.refresh.isEmpty());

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

int main()
{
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
