#pragma once

#include <QCoreApplication>
#include <QDeadlineTimer>
#include <QEvent>
#include <QList>
#include <QObject>
#include <QThread>
#include <algorithm>

// Tells whether a browser panel is still starting. OBS creates a panel's browser on another thread, up to
// half a second after the panel is shown. When OBS exits before that, the browser would be created while
// OBS shuts its browser support down: the two threads then wait for each other and OBS never closes. So
// finishStarting() has to run first.
//
// Takes the panel as a QObject, so it can be tested without OBS.
class BrowserStart : public QObject {
	Q_OBJECT

public:
	// Watch the panel before it is shown: showing it is what starts its browser.
	BrowserStart(QObject *panel, QObject *parent) : QObject(parent)
	{
		panel->installEventFilter(this);
		// String-based because QCefWidget's meta-object lives in obs-browser, not in this plugin.
		connect(panel, SIGNAL(urlChanged(QString)), this, SLOT(markStarted()));
	}

	bool isPending() const { return shown_ && !started_; }

private slots:
	void markStarted() { started_ = true; }

private:
	bool eventFilter(QObject *, QEvent *event) override
	{
		if (event->type() == QEvent::Show)
			shown_ = true;
		return false;
	}

	bool shown_ = false;
	bool started_ = false;
};

// Keeps Qt running, without clicks or keys, until every browser has started or `maxMs` has passed.
inline void finishStarting(const QList<BrowserStart *> &starts, int maxMs)
{
	constexpr int STEP_MS = 5;
	const QDeadlineTimer deadline(maxMs);
	const auto isPending = [](const BrowserStart *start) {
		return start->isPending();
	};
	while (std::any_of(starts.begin(), starts.end(), isPending) && !deadline.hasExpired()) {
		QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);
		QThread::msleep(STEP_MS);
	}
}
