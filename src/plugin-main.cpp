#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>
#include <QTimer>

#include "newsroom-dock.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

static NewsroomDock *dock = nullptr;

bool obs_module_load(void)
{
	QTimer::singleShot(0, [] {
		dock = new NewsroomDock();
		if (!obs_frontend_add_dock_by_id("newsroom-control", "Newsroom Control", dock)) {
			obs_log(LOG_ERROR, "Could not register Newsroom Control dock");
			delete dock;
			dock = nullptr;
		}
	});
	obs_log(LOG_INFO, "Newsroom Control loaded (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_dock("newsroom-control");
	if (dock)
		dock->deleteLater();
	dock = nullptr;
}
