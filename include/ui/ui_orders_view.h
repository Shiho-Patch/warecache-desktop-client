#ifndef UI_ORDERS_VIEW_H
#define UI_ORDERS_VIEW_H
#include <imgui.h>
#include <wc-api/wc-api-cpp.h>

void show_orders_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions);
#endif /* UI_ORDERS_VIEW_H */
