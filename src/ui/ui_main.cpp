#include <ui/ui_main.h>
#include <ui/ui_menu_bar.h>


bool root_view(void){
    static enum view_type current_view = project_view;
    /* Create menu items */
    bool quit = show_menu_bar( &current_view );

    /* Put the different items into columns*/
    static ImGuiTableFlags table_flags =
        ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable |
        ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV |
        ImGuiTableFlags_Reorderable | ImGuiTableFlags_ContextMenuInBody;

    switch (current_view) {

    case part_view:
        break;
    case inventory_view:
        break;
    case project_view:
        default:
        break;
    }

    return quit;
}