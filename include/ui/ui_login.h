#ifndef LOGIN_POPUP_H
#define LOGIN_POPUP_H
#include <imgui.h>
#include <settings/settings.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

void login_popup(DataCache** cache, WCSettings* settings, bool* login_status);

#endif /* LOGIN_POPUP_H */
