#include "youtube-live.hpp"

#include <QRegularExpression>
#include <string>

#include <obs-module.h>
#include <plugin-support.h>

#include "core/http.hpp"

namespace {

YouTubeLive::Status readPage(const std::string &page, QString &videoId)
{
	// While a stream is live or scheduled, /live is that video's watch page and its canonical link
	// names the video. Otherwise it is the channel's own page. A scheduled stream doesn't count: they
	// can sit there for months after being abandoned, so the video must also be on air now.
	static const QRegularExpression canonical(QStringLiteral(
		"<link rel=\"canonical\" href=\"https://www\\.youtube\\.com/watch\\?v=([A-Za-z0-9_-]{11})\""));
	static const QRegularExpression onAir(QStringLiteral("\"liveBroadcastDetails\":\\{\"isLiveNow\":true"));
	const QString text = QString::fromUtf8(page.data(), qsizetype(page.size()));
	const auto match = canonical.match(text);
	if (match.hasMatch() && onAir.match(text).hasMatch()) {
		videoId = match.captured(1);
		return YouTubeLive::Status::Live;
	}
	return YouTubeLive::Status::Offline;
}

} // namespace

YouTubeLive::YouTubeLive(QObject *parent) : Worker(parent) {}

YouTubeLive::~YouTubeLive()
{
	stop();
}

void YouTubeLive::lookup(const QString &channel)
{
	if (busy())
		return;
	start([this, channel] {
		Http::Options options;
		// A channel's /live page is around a megabyte; stop reading well past that.
		options.maxBody = 6 * 1024 * 1024;
		options.followRedirects = true;
		// The page YouTube sends a browser, not the one for unknown clients.
		options.userAgent = "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
				    "(KHTML, like Gecko) Chrome/127.0.0.0 Safari/537.36";
		// Skips the cookie-consent page YouTube shows in some regions instead of the channel.
		options.cookie = "SOCS=CAI";
		const Http::Response response = Http::send("GET", "https://www.youtube.com/" + channel.toStdString() + "/live",
							   {}, {}, cancel_, options);

		Status status = Status::Failed;
		QString videoId;
		if (response.ok && response.status == 404)
			status = Status::NotFound;
		else if (response.ok && response.status == 200)
			status = readPage(response.body, videoId);
		else if (!cancel_)
			obs_log(LOG_INFO, "YouTube live check failed (HTTP %ld)", response.status);
		post([this, channel, status, videoId] { emit finished(channel, status, videoId); });
	});
}
