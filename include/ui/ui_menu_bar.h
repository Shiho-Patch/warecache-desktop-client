#ifndef UI_MENU_BAR_H
#define UI_MENU_BAR_H

#include <imgui.h>
#include <ui/ui_view_settings.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

bool show_menu_bar(enum view_type *view, DataCache ***cache);

#endif /* UI_MENU_BAR_H */