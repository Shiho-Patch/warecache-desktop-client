#include "imgui.h"
#include <ui/ui_main.h>
#include <ui/ui_menu_bar.h>
#include <ui/ui_part_view.h>
#include <ui/ui_prj_view.h>
#include <ui/ui_inv_view.h>
#include <utils.h>

bool root_view(DataCache*** cache, struct fonts_t fonts, bool db_connected){
    static enum view_type current_view = project_view;
    /* Create menu items */
    bool quit = show_menu_bar(& current_view, cache);

    /* Put the different items into columns*/
    static ImGuiTableFlags table_flags =
        ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable |
        ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV |
        ImGuiTableFlags_Reorderable | ImGuiTableFlags_ContextMenuInBody;

    switch (current_view) {
        case part_view:
            show_part_view(*cache, table_flags);
            break;
        case inventory_view:
            show_inv_view(*cache, table_flags);
            break;
        case project_view:
            show_prj_view(*cache, table_flags);
            break;
        default:
            break;
    }

    ImGui::Dummy(ImVec2(0.0f, 8.0f));

    /* Check status of database connection */
    if( db_connected ){
        ImGui::Text("\uec7c | Server Connected");
    }
    else {
        ImGui::Text("\uec80 | Server Disconnected");
    }

    return quit;
}
