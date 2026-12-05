#include "main-service.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>

MainService readMainService()
{
	MainService info;
	info.signature = QStringLiteral("none");

	// The frontend owns this service; we must not release it.
	obs_service_t *service = obs_frontend_get_streaming_service();
	if (!service)
		return info;

	const QString type = QString::fromUtf8(obs_service_get_type(service));
	const QString server =
		QString::fromUtf8(obs_service_get_connect_info(service, OBS_SERVICE_CONNECT_INFO_SERVER_URL));
	const char *keyRaw = obs_service_get_connect_info(service, OBS_SERVICE_CONNECT_INFO_STREAM_KEY);
	info.hasKey = keyRaw && *keyRaw;

	obs_data_t *settings = obs_service_get_settings(service);
	const QString serviceName = QString::fromUtf8(obs_data_get_string(settings, "service"));
	obs_data_release(settings);

	info.platformId = detectPlatform(type, serviceName, server);
	info.displayName = isListed(type, serviceName) ? serviceName : QStringLiteral("Custom");
	info.signature = QStringLiteral("%1|%2|%3|%4").arg(type, serviceName, server).arg(info.hasKey);
	return info;
}
