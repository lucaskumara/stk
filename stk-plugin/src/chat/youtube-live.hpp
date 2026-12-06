#pragma once

#include <QString>

#include "core/worker.hpp"

// YouTube chat belongs to a live video, not a channel. This finds the channel's current live video by
// fetching its public /live page, the same page a browser would get, and reading the video it points
// at. No API key, so no API quota.
//
// One lookup at a time, on the worker thread. The result arrives on the Qt thread through `finished`.
class YouTubeLive : public Worker {
	Q_OBJECT

public:
	enum class Status { Live, Offline, NotFound, Failed };

	explicit YouTubeLive(QObject *parent = nullptr);
	~YouTubeLive() override;

	// `channel` is a normalised "@handle" or "channel/UC...". Ignored while a lookup is running.
	void lookup(const QString &channel);

signals:
	void finished(const QString &channel, YouTubeLive::Status status, const QString &videoId);
};
