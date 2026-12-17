#pragma once

#include <QObject>
#include <memory>
#include <vector>

#include "destination-config.hpp"

typedef struct calldata calldata_t;

// Runs one extra RTMP output per destination, sharing the encoders of OBS's main stream.
class ExtraStreams : public QObject {
	Q_OBJECT

public:
	enum class State { Idle, Connecting, Live, Reconnecting, Error };

	explicit ExtraStreams(QObject *parent = nullptr);
	~ExtraStreams() override;

	// Call once the main stream is running so its encoders exist.
	void start(const std::vector<DestinationConfig> &targets);
	// Begins stopping every extra output.
	void stop();
	// Frees the outputs. Safe to call repeatedly.
	void release();

signals:
	void stateChanged(const QString &id, ExtraStreams::State state, const QString &message);

private:
	struct Target;

	// May be called from any thread; the signal is delivered on this object's thread.
	void notify(const QString &id, State state, const QString &message);
	void failAll(const std::vector<DestinationConfig> &targets, const QString &message);

	// Connects or disconnects every output signal handler, so the two can't drift apart.
	static void bindSignals(Target &target, bool connect);
	template<State S> static void onState(void *data, calldata_t *params);
	static void onStop(void *data, calldata_t *params);

	std::vector<std::unique_ptr<Target>> targets_;
};
