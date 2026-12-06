#pragma once

#include <QMetaObject>
#include <QObject>
#include <QPointer>
#include <atomic>
#include <functional>
#include <thread>

// Runs one platform job at a time on its own thread and hands results back to the Qt thread.
// Subclasses must call stop() in their destructor: the job runs code in this plugin, which OBS
// unloads at exit, so it has to end first.
class Worker : public QObject {
public:
	using QObject::QObject;

	bool busy() const { return thread_.joinable() && !done_; }

protected:
	void start(std::function<void()> job)
	{
		if (thread_.joinable())
			thread_.join();
		cancel_ = false;
		done_ = false;
		thread_ = std::thread([this, job] {
			job();
			done_ = true;
		});
	}

	// Runs fn on the Qt thread, unless the job was cancelled or this object is gone by then.
	void post(std::function<void()> fn)
	{
		if (cancel_)
			return;
		QPointer<Worker> self(this);
		QMetaObject::invokeMethod(
			this,
			[self, fn] {
				if (self)
					fn();
			},
			Qt::QueuedConnection);
	}

	void stop()
	{
		cancel_ = true;
		if (thread_.joinable())
			thread_.join();
	}

	std::atomic<bool> cancel_{false};

private:
	std::thread thread_;
	std::atomic<bool> done_{true};
};
