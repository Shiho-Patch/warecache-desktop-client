#include <ui/ui_main.h>
#include <ui/ui_menu_bar.h>
#include <ui/ui_part_view.h>
#include <ui/ui_prj_view.h>
#include <ui/ui_inv_view.h>

bool root_view(DataCache** cache, bool db_connected){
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
            show_part_view(cache, table_flags);
            break;
        case inventory_view:
            show_inv_view(cache, table_flags);
            break;
        case project_view:
            show_prj_view(cache, table_flags);
            break;
        default:
            break;
    }

    /* Check status of database connection */
    if( db_connected ){
        ImGui::Text("Server Connected");
    }
    else {
        ImGui::Text("Server Disconnected");
    }

    return quit;
}
