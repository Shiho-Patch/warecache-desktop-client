#ifndef USERS_WINDOW_H
#define USERS_WINDOW_H

#include <imgui.h>
#include <settings/settings.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

void show_users_view(DataCache** cache, WCSettings* settings, ImVec2 dimensions);
#endif /* USERS_WINDOW_H */
