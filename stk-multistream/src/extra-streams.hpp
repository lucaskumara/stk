#pragma once

#include <QElapsedTimer>
#include <QObject>
#include <memory>
#include <vector>

#include "destination-config.hpp"
#include "stream-stats.hpp"

typedef struct calldata calldata_t;
typedef struct obs_encoder obs_encoder_t;

// Runs one extra RTMP output per destination, sharing the encoders of OBS's main stream.
class ExtraStreams : public QObject {
	Q_OBJECT

public:
	enum class State { Idle, Connecting, Live, Reconnecting, Error };

	explicit ExtraStreams(QObject *parent = nullptr);
	~ExtraStreams() override;

	// Call once the main stream is running so its encoders exist. A destination that already has an
	// output must be removed first.
	void start(const std::vector<DestinationConfig> &targets);
	// Zeros when the id has no output. Call on the Qt thread.
	StreamStats stats(const QString &id);
	// Stops and frees one destination's output, leaving the others running.
	void remove(const QString &id);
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
	void startTarget(const DestinationConfig &config, obs_encoder_t *videoEncoder, obs_encoder_t *audioEncoder);
	void failAll(const std::vector<DestinationConfig> &targets, const QString &message);

	static void destroy(Target &target);
	// Connects or disconnects every output signal handler, so the two can't drift apart.
	static void bindSignals(Target &target, bool connect);
	template<State S> static void onState(void *data, calldata_t *params);
	static void onStop(void *data, calldata_t *params);

	std::vector<std::unique_ptr<Target>> targets_;
};
