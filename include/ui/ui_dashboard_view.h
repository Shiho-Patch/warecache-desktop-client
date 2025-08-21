#ifndef DASHBOARD_WINDOW_H
#define DASHBOARD_WINDOW_H

#include <imgui.h>
#include <settings/settings.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

void show_dashboard_view(DataCache** cache, WCSettings* settings, ImVec2 dimensions);
#endif /* DASHBOARD_WINDOW_H */
