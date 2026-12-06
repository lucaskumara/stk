#include "youtube-live.hpp"

#include <QMetaObject>
#include <QPointer>
#include <QRegularExpression>
#include <string>

#include <curl/curl.h>

#include <obs-module.h>
#include <plugin-support.h>

namespace {

// A channel's /live page is around a megabyte; stop reading well past that.
constexpr size_t MAX_PAGE_BYTES = 6 * 1024 * 1024;
constexpr long TIMEOUT_SECONDS = 20;

struct Download {
	std::string body;
	std::atomic<bool> *cancel;
};

size_t onData(char *data, size_t size, size_t count, void *userData)
{
	auto *download = static_cast<Download *>(userData);
	const size_t bytes = size * count;
	if (download->body.size() + bytes > MAX_PAGE_BYTES)
		return 0; // makes curl stop with an error
	download->body.append(data, bytes);
	return bytes;
}

int onProgress(void *userData, curl_off_t, curl_off_t, curl_off_t, curl_off_t)
{
	// Non-zero aborts the transfer, so closing OBS never waits out the timeout.
	return static_cast<Download *>(userData)->cancel->load() ? 1 : 0;
}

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

YouTubeLive::YouTubeLive(QObject *parent) : QObject(parent)
{
	qRegisterMetaType<YouTubeLive::Status>();
}

YouTubeLive::~YouTubeLive()
{
	// The worker runs code in this plugin, which OBS unloads at exit: it must end first.
	cancel_ = true;
	if (worker_.joinable())
		worker_.join();
}

void YouTubeLive::lookup(const QString &channel)
{
	if (busy())
		return;
	if (worker_.joinable())
		worker_.join();

	done_ = false;
	const std::string url = "https://www.youtube.com/" + channel.toStdString() + "/live";
	QPointer<YouTubeLive> self(this);

	worker_ = std::thread([this, self, url, channel] {
		Download download{{}, &cancel_};
		Status status = Status::Failed;
		QString videoId;

		CURL *curl = curl_easy_init();
		if (curl) {
			curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
			curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
			curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 5L);
			curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https");
			curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "https");
			curl_easy_setopt(curl, CURLOPT_TIMEOUT, TIMEOUT_SECONDS);
			curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
			curl_easy_setopt(curl, CURLOPT_USERAGENT,
					 "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
					 "(KHTML, like Gecko) Chrome/127.0.0.0 Safari/537.36");
			// Skips the cookie-consent page YouTube shows in some regions instead of the channel.
			curl_easy_setopt(curl, CURLOPT_COOKIE, "SOCS=CAI");
			curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, onData);
			curl_easy_setopt(curl, CURLOPT_WRITEDATA, &download);
			curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, onProgress);
			curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &download);
			curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);

			const CURLcode result = curl_easy_perform(curl);
			long httpStatus = 0;
			curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpStatus);
			curl_easy_cleanup(curl);

			if (result == CURLE_OK && httpStatus == 404)
				status = Status::NotFound;
			else if (result == CURLE_OK && httpStatus == 200)
				status = readPage(download.body, videoId);
			else if (!cancel_)
				obs_log(LOG_INFO, "YouTube live check failed (curl %d, HTTP %ld)", int(result),
					httpStatus);
		}

		done_ = true;
		if (cancel_)
			return;
		QMetaObject::invokeMethod(
			this,
			[self, channel, status, videoId] {
				if (self)
					emit self->finished(channel, status, videoId);
			},
			Qt::QueuedConnection);
	});
}
