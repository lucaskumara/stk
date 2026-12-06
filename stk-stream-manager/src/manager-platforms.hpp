#pragma once

// The platforms the manager can sync stream info to. Needs only Qt-free C++ so tests can use it.
struct Platform {
	const char *id;
	const char *name;
};

inline constexpr Platform PLATFORMS[] = {
	{"twitch", "Twitch"},
	{"youtube", "YouTube"},
	{"kick", "Kick"},
};
