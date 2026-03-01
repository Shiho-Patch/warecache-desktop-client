#include "imgui.h"
#include "ui/ui_view_settings.h"
#include <ui/ui_main.h>
#include <ui/ui_menu_bar.h>
#include <ui/ui_part_view.h>
#include <ui/ui_prj_view.h>
#include <ui/ui_inv_view.h>
#include <ui/ui_dist_view.h>
#include <ui/ui_orders_view.h>
#include <ui/ui_dashboard_view.h>
#include <ui/ui_settings.h>
#include <utils.h>
#include <ui/ui_users.h>
#include <ui/ui_login.h>
#include <yder.h>


bool root_view(DataCache*** cache, WCSettings* settings, struct fonts_t fonts, bool db_connected){
    static enum view_type current_view = settings->get_default_view();
    static bool is_logged_in = false;

    /* Create menu items */
    bool quit = show_menu_bar(&current_view, cache, settings);

    /* Put the different items into columns*/
    static ImGuiTableFlags table_flags =
        ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedSame |
        ImGuiTableFlags_BordersOuter | ImGuiTableFlags_BordersV |
        ImGuiTableFlags_Reorderable | ImGuiTableFlags_ContextMenuInBody | ImGuiTableFlags_HighlightHoveredColumn;

	float window_height = ImGui::GetWindowSize().y - (ImGui::GetStyle().WindowPadding.y*6);
	float status_height = ImGui::GetStyle().WindowPadding.y + (ImGui::GetFontSize() * 2.5f);
	float window_width  = ImGui::GetWindowSize().x - (ImGui::GetStyle().WindowPadding.x * 2);
	float table_height = window_height - status_height;
	ImVec2 view_dimensions = ImVec2(window_width, table_height);
	ImVec2 status_dimensions = ImVec2(window_width, status_height);

    switch (current_view) {
        case part_view:
            show_part_view(*cache, table_flags, view_dimensions);
            break;
        case inventory_view:
			show_inv_view(*cache, table_flags, view_dimensions);
			break;
        case project_view:
			show_prj_view(*cache, table_flags, view_dimensions);
			break;
        case user_view:
			show_users_view(*cache, settings, view_dimensions);
			break;
        case dashboard_view:
			show_dashboard_view(*cache, settings, view_dimensions);
			break;
		case settings_view:
			show_settings_view(cache, settings, view_dimensions);
			break;
		case dist_view:
			show_dist_view(*cache, table_flags, view_dimensions);
			break;
		case orders_view:
			show_orders_view(*cache, table_flags, view_dimensions);
			break;
    }

    if ( !is_logged_in ){
  		login_popup(*cache, settings, &is_logged_in);
    	// Initialize right after logging in, don't need to duplicate
    	if( is_logged_in ) {
			/* Try loading local cache first for faster startup */
			std::string cache_path = settings->get_cache_path();
			if (!cache_path.empty()) {
				cache_load_from_file(*cache, cache_path.c_str());
			}
	   		/* Initialize data cache */
			if ( !init_cache(*cache) ) {
				y_log_message(Y_LOG_LEVEL_WARNING, "Was not able to initialize the datacache. Check your "
				                                   "internet connection, or server settings");
			}
			else {
				y_log_message(Y_LOG_LEVEL_DEBUG, "Initialized cache after login");
			}
	     }
	}

	// ImGui::Dummy(ImVec2(0, ImGui::GetStyle().WindowPadding.y));
	ImGuiWindowFlags flags
		= ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

	// float bottom_pos = ImGui::GetWindowSize().y - ImGui::GetFrameHeightWithSpacing() - (ImGui::GetStyle().WindowPadding.y * 2);
    // ImGui::SetCursorPosY(bottom_pos);
	ImGui::BeginChild("##status_bar", status_dimensions, 0, flags );
    ImGui::SeparatorText("Status");

    /* Check status of database connection */
    if( db_connected ){
        ImGui::Text("\uec7c | Server Connected");
    }
    else {
        ImGui::Text("\uec80 | Server Disconnected");
    }
    ImGui::EndChild();

	return quit;

}
