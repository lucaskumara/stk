#pragma once

#include <QRegularExpression>
#include <QString>
#include <optional>

// Reads the page YouTube serves at a channel's /live address. Free of OBS so it can be tested.
namespace YouTubePage {

// The video the page shows, only if it is on air right now. While a stream is live or scheduled, /live is
// that video's watch page and its canonical link names the video. Otherwise it is the channel's own page.
// A scheduled stream doesn't count: they can sit there for months after being abandoned.
inline std::optional<QString> liveVideoId(const QString &page)
{
	static const QRegularExpression canonical(QStringLiteral(
		"<link rel=\"canonical\" href=\"https://www\\.youtube\\.com/watch\\?v=([A-Za-z0-9_-]{11})\""));
	static const QRegularExpression onAir(QStringLiteral("\"liveBroadcastDetails\":\\{\"isLiveNow\":true"));

	const auto match = canonical.match(page);
	if (match.hasMatch() && onAir.match(page).hasMatch())
		return match.captured(1);
	return std::nullopt;
}

} // namespace YouTubePage
