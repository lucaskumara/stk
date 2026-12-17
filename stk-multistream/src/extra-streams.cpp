#include "extra-streams.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <plugin-support.h>

namespace {
constexpr int RECONNECT_RETRIES = 20;
constexpr int RECONNECT_DELAY_SEC = 10;
} // namespace

struct ExtraStreams::Target {
	ExtraStreams *owner = nullptr;
	QString id;
	obs_output_t *output = nullptr;
	obs_service_t *service = nullptr;
};

ExtraStreams::ExtraStreams(QObject *parent) : QObject(parent) {}

ExtraStreams::~ExtraStreams()
{
	stop();
	release();
}

void ExtraStreams::notify(const QString &id, State state, const QString &message)
{
	QMetaObject::invokeMethod(
		this, [this, id, state, message] { emit stateChanged(id, state, message); }, Qt::QueuedConnection);
}

void ExtraStreams::failAll(const std::vector<DestinationConfig> &targets, const QString &message)
{
	for (const DestinationConfig &config : targets)
		notify(config.id, State::Error, message);
}

void ExtraStreams::start(const std::vector<DestinationConfig> &targets)
{
	release();

	// Returned with a new reference, so it must be released below.
	obs_output_t *mainOutput = obs_frontend_get_streaming_output();
	if (!mainOutput) {
		failAll(targets, QStringLiteral("OBS has no active stream to share."));
		return;
	}

	obs_encoder_t *videoEncoder = obs_output_get_video_encoder(mainOutput);
	obs_encoder_t *audioEncoder = obs_output_get_audio_encoder(mainOutput, 0);
	// Enhanced Broadcasting sends several video encodes; sharing just one of them would be wrong.
	const bool multitrack = obs_output_get_video_encoder2(mainOutput, 1) != nullptr;

	if (multitrack) {
		failAll(targets,
			QStringLiteral(
				"Turn off Enhanced Broadcasting in Settings > Stream to use extra destinations."));
	} else if (!videoEncoder || !audioEncoder) {
		failAll(targets, QStringLiteral("The main stream has no encoder to share."));
	} else {
		for (const DestinationConfig &config : targets) {
			const QByteArray name = QStringLiteral("multistream-%1").arg(config.id).toUtf8();

			obs_data_t *serviceSettings = obs_data_create();
			obs_data_set_string(serviceSettings, "server", config.effectiveServer().toUtf8().constData());
			obs_data_set_string(serviceSettings, "key", config.streamKey.toUtf8().constData());

			auto target = std::make_unique<Target>();
			target->owner = this;
			target->id = config.id;
			target->service = obs_service_create("rtmp_custom", name.constData(), serviceSettings, nullptr);
			obs_data_release(serviceSettings);
			target->output = obs_output_create("rtmp_output", name.constData(), nullptr, nullptr);

			obs_output_set_service(target->output, target->service);
			obs_output_set_video_encoder(target->output, videoEncoder);
			obs_output_set_audio_encoder(target->output, audioEncoder, 0);
			obs_output_set_reconnect_settings(target->output, RECONNECT_RETRIES, RECONNECT_DELAY_SEC);

			bindSignals(*target, true);

			if (!obs_output_start(target->output)) {
				const char *error = obs_output_get_last_error(target->output);
				notify(config.id, State::Error,
				       error && *error ? QString::fromUtf8(error)
						       : QStringLiteral("Could not start the stream."));
			}
			targets_.push_back(std::move(target));
		}
	}

	obs_output_release(mainOutput);
}

void ExtraStreams::stop()
{
	for (const auto &target : targets_)
		obs_output_stop(target->output);
}

void ExtraStreams::release()
{
	for (const auto &target : targets_) {
		bindSignals(*target, false);
		obs_output_release(target->output);
		obs_service_release(target->service);
	}
	targets_.clear();
}

void ExtraStreams::bindSignals(Target &target, bool connect)
{
	static const struct {
		const char *name;
		signal_callback_t callback;
	} SIGNALS[] = {
		{"starting", onState<State::Connecting>},
		{"start", onState<State::Live>},
		{"stop", onStop},
		{"reconnect", onState<State::Reconnecting>},
		{"reconnect_success", onState<State::Live>},
	};

	signal_handler_t *handler = obs_output_get_signal_handler(target.output);
	for (const auto &signal : SIGNALS) {
		if (connect)
			signal_handler_connect(handler, signal.name, signal.callback, &target);
		else
			signal_handler_disconnect(handler, signal.name, signal.callback, &target);
	}
}

template<ExtraStreams::State S> void ExtraStreams::onState(void *data, calldata_t *)
{
	auto *target = static_cast<Target *>(data);
	target->owner->notify(target->id, S, QString());
}

void ExtraStreams::onStop(void *data, calldata_t *params)
{
	auto *target = static_cast<Target *>(data);
	const long long code = calldata_int(params, "code");
	if (code == OBS_OUTPUT_SUCCESS) {
		target->owner->notify(target->id, State::Idle, QString());
		return;
	}

	const char *error = obs_output_get_last_error(target->output);
	target->owner->notify(target->id, State::Error,
			      error && *error ? QString::fromUtf8(error)
					      : QStringLiteral("Disconnected (error code %1).").arg(code));
}
