#pragma once

#include <QString>

struct Platform {
	const char *id;
	const char *name;
	// nullptr when the user has to supply the server URL themselves.
	const char *defaultServer;
};

inline constexpr Platform PLATFORMS[] = {
	{"twitch", "Twitch", "rtmp://live.twitch.tv/app"},
	{"youtube", "YouTube", "rtmps://a.rtmps.youtube.com:443/live2"},
	{"kick", "Kick", nullptr},
};

struct DestinationConfig {
	QString id;
	QString name;
	QString defaultServer;
	bool enabled = false;
	bool customServer = false;
	QString serverUrl;
	QString streamKey;

	bool hasDefaultServer() const { return !defaultServer.isEmpty(); }

	QString effectiveServer() const
	{
		return (customServer || !hasDefaultServer()) ? serverUrl : defaultServer;
	}

	bool isConfigured() const { return !streamKey.isEmpty() && !effectiveServer().isEmpty(); }
};
