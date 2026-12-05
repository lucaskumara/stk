// Checks for the plugin's pure logic: what channel a pasted name or link becomes, and which pages
// that opens. Built as its own program (no OBS needed) and run with ctest; see CLAUDE.md.

#include <cstdio>

#include "../src/chat-platforms.hpp"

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
	CHECK(Channels::chatUrl(youtube, "dQw4w9WgXcQ") == "https://www.youtube.com/live_chat?is_popout=1&v=dQw4w9WgXcQ");
	CHECK(Channels::channelPageUrl(youtube) == "https://www.youtube.com/@Foo");

	ChatConfig byId{"youtube", "YouTube", "channel/UCabcdefghijklmnopqrstuv"};
	CHECK(Channels::displayName(byId) == "UCabcdefghijklmnopqrstuv");
}

int main()
{
	normalisesYouTube();
	normalisesTwitchAndKick();
	buildsPageUrls();
	if (failures == 0)
		std::printf("All plugin checks passed.\n");
	return failures == 0 ? 0 : 1;
}
