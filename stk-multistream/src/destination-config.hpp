#pragma once

#include <QSet>
#include <QString>
#include <QStringList>
#include <QUrl>

struct Platform {
	const char *id;
	const char *name;
	// nullptr when the user has to supply the server URL themselves.
	const char *defaultServer;
	// Where the user finds their stream key. Fixed, trusted addresses only.
	const char *keyLink;
};

inline constexpr Platform PLATFORMS[] = {
	{"twitch", "Twitch", "rtmp://live.twitch.tv/app", "https://dashboard.twitch.tv/settings/stream"},
	{"youtube", "YouTube", "rtmps://a.rtmps.youtube.com:443/live2", "https://www.youtube.com/live_dashboard"},
	{"kick", "Kick", nullptr, "https://kick.com/dashboard/stream"},
};

namespace Validation {

constexpr int MAX_KEY_LENGTH = 512;
constexpr int MAX_URL_LENGTH = 1024;

// Spaces and control characters are rejected outright: the key is joined onto the server URL, and a
// space would let a pasted value smuggle extra options into the RTMP connection string.
inline bool hasUnsafeCharacters(const QString &text)
{
	for (const QChar c : text) {
		if (c.unicode() <= 0x20 || c.unicode() >= 0x7f)
			return true;
	}
	return false;
}

// Returns a user-facing problem, or an empty string if the key is fine.
inline QString checkStreamKey(const QString &key)
{
	if (key.isEmpty())
		return QStringLiteral("Enter your stream key.");
	if (key.size() > MAX_KEY_LENGTH)
		return QStringLiteral("That stream key is too long.");
	if (hasUnsafeCharacters(key))
		return QStringLiteral(
			"The stream key can't contain spaces or special characters. Try copying it again.");
	return QString();
}

inline QString checkServerUrl(const QString &url)
{
	if (url.isEmpty())
		return QStringLiteral("Enter the server URL.");
	if (url.size() > MAX_URL_LENGTH || hasUnsafeCharacters(url))
		return QStringLiteral("That server URL isn't valid. Try copying it again.");

	const QString lower = url.toLower();
	if (!lower.startsWith("rtmp://") && !lower.startsWith("rtmps://"))
		return QStringLiteral("The server URL must start with rtmp:// or rtmps://");

	const QUrl parsed(url, QUrl::StrictMode);
	if (!parsed.isValid() || parsed.host().isEmpty())
		return QStringLiteral("That server URL isn't valid. It should look like rtmps://host/app");
	return QString();
}

// Error text from a remote server could echo the key back, and it ends up in a tooltip.
inline QString redact(QString text, const QString &secret)
{
	if (!secret.isEmpty())
		text.replace(secret, QStringLiteral("***"));
	text.truncate(300);
	return text;
}

} // namespace Validation

struct DestinationConfig {
	QString id;
	QString name;
	QString defaultServer;
	QString keyLink;
	bool enabled = false;
	// Locked in the dock so it can't be switched or edited by accident.
	bool locked = false;
	// Only used when the platform has no default server (Kick).
	QString serverUrl;
	QString streamKey;

	bool hasDefaultServer() const { return !defaultServer.isEmpty(); }

	QString effectiveServer() const { return hasDefaultServer() ? defaultServer : serverUrl; }

	// Checked here rather than only when saving so a hand-edited settings file can't be used either.
	bool isConfigured() const
	{
		return Validation::checkStreamKey(streamKey).isEmpty() &&
		       Validation::checkServerUrl(effectiveServer()).isEmpty();
	}
};

// Whether an extra output should be running for this destination while OBS streams.
inline bool shouldStream(const DestinationConfig &config)
{
	return config.enabled && config.isConfigured();
}

// Why a command that changes a row is refused, or empty when it's allowed. Being live is no reason:
// the lock is the only thing the user has to undo.
inline QString rowRefusal(const QString &type, bool isMain, const DestinationConfig &config)
{
	if (isMain)
		return QStringLiteral("This platform is set up in OBS Settings > Stream.");
	if (config.locked && type != "setLocked")
		return QStringLiteral("Unlock %1 first.").arg(config.name);
	return QString();
}

// True when `order` names every id in `known` exactly once, and nothing else.
inline bool isCompleteOrder(const QStringList &order, const QStringList &known)
{
	return order.size() == known.size() &&
	       QSet<QString>(order.begin(), order.end()) == QSet<QString>(known.begin(), known.end());
}

// A config for `platform` with nothing saved yet.
inline DestinationConfig makeDestination(const Platform &platform)
{
	DestinationConfig config;
	config.id = QString::fromUtf8(platform.id);
	config.name = QString::fromUtf8(platform.name);
	config.keyLink = QString::fromUtf8(platform.keyLink);
	if (platform.defaultServer)
		config.defaultServer = QString::fromUtf8(platform.defaultServer);
	return config;
}
