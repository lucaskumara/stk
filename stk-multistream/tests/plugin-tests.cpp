// Checks for the plugin's pure logic: what decides which streams start and what may be saved.
// Built as its own program (no OBS needed) and run with ctest; see CLAUDE.md.

#include <cstdio>

#include "../src/destination-config.hpp"
#include "../src/main-service.hpp"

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

int main()
{
	detectsMainPlatform();
	checksStreamKeys();
	checksServerUrls();
	redactsSecrets();
	knowsWhenConfigured();
	if (failures == 0)
		std::printf("All plugin checks passed.\n");
	return failures == 0 ? 0 : 1;
}
