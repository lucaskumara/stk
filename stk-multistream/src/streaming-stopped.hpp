#pragma once

#include <QObject>

// Calls `receiver`'s onStreamingStopped(bool withDelay) whenever OBS's main window says the stream ended.
//
// Needed because a stream that fails to start only gets OBS_FRONTEND_EVENT_STREAMING_STARTING, never
// STOPPED. The window's own signal covers that case. Queued, as the frontend events are, so the two
// arrive in the order OBS sent them. False if this OBS has no such signal.
inline bool connectStreamingStopped(QObject *mainWindow, QObject *receiver)
{
	return QObject::connect(mainWindow, SIGNAL(StreamingStopped(bool)), receiver, SLOT(onStreamingStopped(bool)),
				Qt::QueuedConnection);
}
