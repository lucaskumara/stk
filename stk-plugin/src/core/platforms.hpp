#pragma once

// The platforms every dock knows, in their default order. The id is what the pages and the settings
// files use. Plain C++ so the tests can use it. Every address here is fixed and trusted: none comes
// from the page.
struct Platform {
	const char *id;
	const char *name;
	// Multistream: the RTMP server, or nullptr when the user has to supply it (Kick's is per-account).
	const char *defaultServer;
	// Multistream: where the user finds their stream key.
	const char *keyPage;
	// Chat: the channel's page, for "Open <platform>"; %1 is the channel.
	const char *channelPage;
};

inline constexpr Platform PLATFORMS[] = {
	{"twitch", "Twitch", "rtmp://live.twitch.tv/app", "https://dashboard.twitch.tv/settings/stream",
	 "https://www.twitch.tv/%1"},
	{"youtube", "YouTube", "rtmps://a.rtmps.youtube.com:443/live2", "https://www.youtube.com/live_dashboard",
	 "https://www.youtube.com/%1"},
	{"kick", "Kick", nullptr, "https://kick.com/dashboard/stream", "https://kick.com/%1"},
};
