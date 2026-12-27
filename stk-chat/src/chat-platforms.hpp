#pragma once

#include <QRegularExpression>
#include <QString>
#include <QUrl>
#include <array>

// The three chats the dock knows. The id is what the page and the settings file use.
struct Platform {
	const char *id;
	const char *name;
	// Where "Open <platform>" goes; %1 is the channel.
	const char *channelPage;
	// The platform's popout chat; %1 is the channel, or for YouTube the live video's id.
	const char *chatPage;
};

inline constexpr std::array<Platform, 3> PLATFORMS{{
	{"twitch", "Twitch", "https://www.twitch.tv/%1", "https://www.twitch.tv/popout/%1/chat?popout="},
	{"youtube", "YouTube", "https://www.youtube.com/%1", "https://www.youtube.com/live_chat?is_popout=1&v=%1"},
	{"kick", "Kick", "https://kick.com/%1", "https://kick.com/popout/%1/chat"},
}};

struct ChatConfig {
	QString id;
	QString name;
	// Normalised: a Twitch or Kick channel name, or a YouTube "@handle" or "channel/UC...". Keeps the
	// capitals the user typed, for showing; URLs lowercase Twitch and Kick names themselves.
	QString channel;
	bool enabled = false;
	// Locked in the dock so it can't be switched or edited by accident.
	bool locked = false;

	bool isConfigured() const { return !channel.isEmpty(); }
	bool isYouTube() const { return id == QLatin1String("youtube"); }
	// Switched on, with a channel to show.
	bool isOn() const { return enabled && isConfigured(); }
};

namespace Channels {

// What people paste: a bare name, an @handle, or a link to the channel. Returns the normalised
// channel, or an empty string with a user-facing problem in `problem`.
inline QString normalise(const QString &platformId, QString input, QString &problem)
{
	// Links copied from a browser have other alphabets percent-encoded.
	input = QUrl::fromPercentEncoding(input.trimmed().toUtf8());
	problem.clear();
	if (input.isEmpty()) {
		problem = QStringLiteral("Enter a channel.");
		return QString();
	}
	if (input.size() > 200) {
		problem = QStringLiteral("That's too long for a channel.");
		return QString();
	}

	// Accept links: keep only the path.
	static const QRegularExpression scheme(QStringLiteral("^(https?://)?(www\\.|m\\.)?"),
					       QRegularExpression::CaseInsensitiveOption);
	input.remove(scheme);

	if (platformId == QLatin1String("youtube")) {
		input.remove(QRegularExpression(QStringLiteral("^youtube\\.com/"),
						QRegularExpression::CaseInsensitiveOption));
		// A bare name with a path or query after it is some other kind of link (/user/..., /watch?v=...).
		const bool bareName = !input.contains(QLatin1Char('/')) && !input.contains(QLatin1Char('?'));
		input = input.section(QLatin1Char('?'), 0, 0);
		static const QRegularExpression handle(
			QStringLiteral("^@?([\\p{L}\\p{M}\\p{N}._\\x{00B7}-]{3,30})(/.*)?$"));
		static const QRegularExpression channelId(QStringLiteral("^channel/(UC[A-Za-z0-9_-]{22})(/.*)?$"));
		auto id = channelId.match(input);
		if (id.hasMatch())
			return QStringLiteral("channel/") + id.captured(1);
		auto h = handle.match(input);
		if (h.hasMatch() && (input.startsWith(QLatin1Char('@')) || bareName))
			return QStringLiteral("@") + h.captured(1);
		problem = QStringLiteral("Use your @handle or a link to your channel.");
		return QString();
	}

	const bool twitch = platformId == QLatin1String("twitch");
	input.remove(QRegularExpression(twitch ? QStringLiteral("^twitch\\.tv/") : QStringLiteral("^kick\\.com/"),
					QRegularExpression::CaseInsensitiveOption));
	// Chat's own links (popout/<channel>/chat, moderator/<channel>) name the channel second.
	static const QRegularExpression chatLink(QStringLiteral("^((popout|moderator)/)+(?=.)"),
						 QRegularExpression::CaseInsensitiveOption);
	input.remove(chatLink);
	input = input.section(QLatin1Char('/'), 0, 0).section(QLatin1Char('?'), 0, 0);
	static const QRegularExpression twitchName(QStringLiteral("^[A-Za-z0-9_]{3,25}$"));
	static const QRegularExpression kickName(QStringLiteral("^[A-Za-z0-9_-]{3,25}$"));
	if ((twitch ? twitchName : kickName).match(input).hasMatch())
		return input;
	problem = twitch ? QStringLiteral("Twitch channel names are 3 to 25 letters, numbers or underscores.")
			 : QStringLiteral("Kick channel names are 3 to 25 letters, numbers, dashes or underscores.");
	return QString();
}

// The platform's own chat page for a channel. YouTube's needs the live video's id instead.
inline QString chatUrl(const ChatConfig &config, const QString &youtubeVideoId = QString())
{
	if (config.isYouTube() && youtubeVideoId.isEmpty())
		return QString();
	const QString arg = config.isYouTube() ? youtubeVideoId : config.channel.toLower();
	for (const Platform &platform : PLATFORMS) {
		if (config.id == QLatin1String(platform.id))
			return QString::fromUtf8(platform.chatPage).arg(arg);
	}
	return QString();
}

inline QString channelPageUrl(const ChatConfig &config)
{
	const QString channel = config.isYouTube() ? config.channel : config.channel.toLower();
	for (const Platform &platform : PLATFORMS) {
		if (config.id == QLatin1String(platform.id))
			return QString::fromUtf8(platform.channelPage).arg(channel);
	}
	return QString();
}

// How the channel reads in the dock: YouTube's "channel/UC..." shows as just the id.
inline QString displayName(const ChatConfig &config)
{
	const QLatin1String prefix("channel/");
	if (config.channel.startsWith(prefix))
		return config.channel.mid(prefix.size());
	return config.channel;
}

} // namespace Channels
