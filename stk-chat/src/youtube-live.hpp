#pragma once

#include <QObject>
#include <QString>
#include <atomic>
#include <thread>

// YouTube chat belongs to a live video, not a channel. This finds the channel's current live
// video (scheduled ones don't count) by fetching its public /live page, the same page a browser would get, and reading
// the video it points at. No API key, so no API quota.
//
// One lookup at a time, on a worker thread. The result arrives on the Qt thread through `finished`.
class YouTubeLive : public QObject {
	Q_OBJECT

public:
	enum class Status { Live, Offline, NotFound, Failed };

	explicit YouTubeLive(QObject *parent = nullptr);
	~YouTubeLive() override;

	bool busy() const { return worker_.joinable() && !done_; }
	// `channel` is a normalised "@handle" or "channel/UC...". Ignored while a lookup is running.
	void lookup(const QString &channel);

signals:
	void finished(const QString &channel, YouTubeLive::Status status, const QString &videoId);

private:
	std::thread worker_;
	std::atomic<bool> cancel_{false};
	std::atomic<bool> done_{true};
};
