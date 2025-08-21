#ifndef SETTINGS_WINDOW_H
#define SETTINGS_WINDOW_H

#include <imgui.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>
#include <settings/settings.h>

void show_settings_view(DataCache*** cache, WCSettings* settings, ImVec2 dimensions);
// int server_settings_window(bool* show, DataCache*** cache, WCSettings* settings);
#endif /* SETTINGS_WINDOW_H */
