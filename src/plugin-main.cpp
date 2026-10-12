#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include "multistream-dock.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

static constexpr const char *DOCK_ID = "stk-multistream-dock";

bool obs_module_load(void)
{
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_post_load(void)
{
	// OBS takes ownership of the widget and manages its dock chrome and layout.
	obs_frontend_add_dock_by_id(DOCK_ID, "Stream Toolkit Multistream", new MultistreamDock());
}

void obs_module_unload(void)
{
	obs_log(LOG_INFO, "plugin unloaded");
}
