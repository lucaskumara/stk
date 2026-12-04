#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <curl/curl.h>

#include "chat-dock.hpp"

OBS_DECLARE_MODULE()

static constexpr const char *DOCK_ID = "stk-chat-dock";

bool obs_module_load(void)
{
	// Reference-counted, so this is safe alongside OBS's own use of curl.
	curl_global_init(CURL_GLOBAL_DEFAULT);
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	// OBS takes ownership of the widget and manages its dock chrome and layout.
	obs_frontend_add_dock_by_id(DOCK_ID, "STK Chat", new ChatDock());
}

void obs_module_unload(void)
{
	curl_global_cleanup();
}
