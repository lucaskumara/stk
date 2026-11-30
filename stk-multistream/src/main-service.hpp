#pragma once

#include <QString>

// What OBS's Settings > Stream page is currently set to.
struct MainService {
	// One of the PLATFORMS ids, or empty if the main service is not one of them.
	QString platformId;
	QString displayName;
	bool hasKey = false;
	// Changes whenever anything above could have changed; lets callers skip no-op refreshes.
	QString signature;
};

MainService readMainService();
