#pragma once

#include <QString>

// What OBS's Settings > Stream page is currently set to.
struct MainService {
	// One of the PLATFORMS ids, or empty if the main service is not one of them.
	QString platformId;
	QString displayName;
	bool hasKey = false;
	// Changes whenever anything above could have changed; lets callers skip no-op refreshes.
	QString signature;
};

MainService readMainService();

// True when the service was picked from OBS's own list rather than set up as a custom server.
inline bool isListed(const QString &type, const QString &serviceName)
{
	return type == QLatin1String("rtmp_common") && !serviceName.isEmpty();
}

// Maps the main service to one of the PLATFORMS ids, or empty when it is none of them.
inline QString detectPlatform(const QString &type, const QString &serviceName, const QString &server)
{
	// A service picked from OBS's list is known by its name. Its server can mislead: Amazon IVS shares
	// Twitch's servers, and Whowatch shares Kick's.
	const QString haystack = (isListed(type, serviceName) ? serviceName : server).toLower();
	// For a custom server: both run on Amazon IVS, Twitch at <region>.contribute.live-video.net and
	// Kick at <id>.global-contribute.live-video.net.
	const bool kickIngest = haystack.contains(QLatin1String("global-contribute.live-video.net"));
	if (haystack.contains(QLatin1String("twitch")) ||
	    (haystack.contains(QLatin1String("contribute.live-video.net")) && !kickIngest))
		return QStringLiteral("twitch");
	if (haystack.contains(QLatin1String("youtube")) || haystack.contains(QLatin1String("youtu.be")))
		return QStringLiteral("youtube");
	if (haystack.contains(QLatin1String("kick")) || kickIngest)
		return QStringLiteral("kick");
	return QString();
}
