#include "ui/ui_view_settings.h"
#include <ui/ui_menu_bar.h>
#include <ui/ui_parts.h>
#include <ui/ui_prjs.h>
#include <ui/ui_boms.h>
#include <ui/ui_import.h>
#include <ui/ui_settings.h>

bool show_menu_bar(enum view_type *view, DataCache ***cache, WCSettings* settings) {
    static bool show_new_part_window = false;
    static bool show_new_bom_window = false;
    static bool show_new_prj_window = false;
    static bool show_import_part_window = false;
    static bool show_import_bom_window = false;
    static bool show_server_settings = false;

	static bool show_debug_windows = false;


    bool retval = true;

    /* Windows spawned from menu bar */
    if( show_new_part_window ){
        new_part_window(&show_new_part_window, *cache);
    }
    if (show_new_prj_window) {
    	new_prj_window(&show_new_prj_window, *cache);
    }
    if (show_import_part_window) {
   		import_part_window(&show_import_part_window, *cache);
    }
    if (show_import_bom_window) {
   		import_bom_window(&show_import_bom_window, *cache);
    }
    if (show_new_bom_window) {
        new_bom_window(&show_new_bom_window, *cache);
	}
	if (show_debug_windows) {
		ImGui::ShowMetricsWindow(&show_debug_windows);
	}
    // if (show_server_settings) {
    //     int retval = server_settings_window(&show_server_settings, cache, settings);
    //     if( retval < 0) {
    //         y_log_message(Y_LOG_LEVEL_ERROR, "Could not connect to server with changed settings");
    //     }
    //     else if (retval > 0 ) {
    //         y_log_message(Y_LOG_LEVEL_INFO, "Updated server connection string");

    //     }
    // }

    if (ImGui::BeginMenuBar())
    {
        if( ImGui::BeginMenu("File")) {
            /* File Menu */
            if (ImGui::MenuItem("New Part")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "New Part menu clicked");
                show_new_part_window = true;
            }
            // else if (ImGui::MenuItem("New BOM")) {
            //     y_log_message(Y_LOG_LEVEL_DEBUG, "New BOM menu clicked");
            //     show_new_bom_window = true;
            // }
            else if (ImGui::MenuItem("New Project")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "New Project menu clicked");
                show_new_prj_window = true;
            }
            else if (ImGui::MenuItem("Import Parts")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Import Parts menu clicked");
                /* Open file dialog */
                show_import_part_window = true;
            }
            else if (ImGui::MenuItem("Import BOM")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Import Bom menu clicked");
                /* Open file dialog */
                show_import_bom_window = true;
            }
            else if (ImGui::MenuItem("Quit")) {
                /* Exit application, run flag should be terminated */
                retval = false;
            }
            ImGui::EndMenu();

        }
        /* Edit Menu */
        if (ImGui::BeginMenu("Edit")) {
            // if (ImGui::MenuItem("Edit Project")) {

            // }
            // else if (ImGui::MenuItem("Edit Part")) {
            //     y_log_message(Y_LOG_LEVEL_DEBUG, "Edit Part menu clicked");
            // }
            if (ImGui::MenuItem("Application Settings")) {
                *view = settings_view;
            }
            ImGui::EndMenu();
        }

        /* View Menu */
		if ( ImGui::BeginMenu("View") ) {
			// if ( ImGui::MenuItem("Dashboard View") ) {
			// 	*view = dashboard_view;
			// }
			if (ImGui::MenuItem("Project View")) {
                *view = project_view;
            }
            else if (ImGui::MenuItem("Part View")) {
                *view = part_view;
            }
            else if (ImGui::MenuItem("Inventory View")) {
                *view = inventory_view;
			}
			else if ( ImGui::MenuItem("User View") ) {
				*view = user_view;
			}
			else if ( ImGui::MenuItem("Distributor View") ) {
				*view = dist_view;
			}
			// else if ( ImGui::MenuItem("Orders View") ) {
			// 	*view = orders_view;
			// }
			/* Can't use default here, since it causes jittery operation.
             * Don't add else clause!! */
            ImGui::EndMenu();
        }

        /* Network Menu */
        // if (ImGui::BeginMenu("Network")) {
        //     if (ImGui::MenuItem("Connect")) {
        //         y_log_message(Y_LOG_LEVEL_DEBUG, "Clicked Network->connect");
        //     }
        //     else if (ImGui::MenuItem("Server Settings")) {
        //         show_server_settings = true;
        //     }
        //     // else if (ImGui::MenuItem("Server Status")) {

        //     // }
        //     ImGui::EndMenu();
        // }

        /* Help Menu */
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About")) {

            }
            else if (ImGui::MenuItem("Documentation")) {

                #ifdef _WIN32
                    const std::string command = "start ";
                #elif __APPLE__
                    const std::string command = "open ";
                #elif __linux__
                    const std::string command = "xdg-open ";
                #else
                    // Handle other operating systems or provide a fallback
                    // For example, print a message indicating no support
                    #error "OS Not handled!"; 
                #endif
                std::string full_command = command + "https://docs.warecache.com";
                std::system(full_command.c_str());
			}
			else if ( ImGui::MenuItem("Debug Logs") ) {
				show_debug_windows = !show_debug_windows;
			}
            else if (ImGui::MenuItem("Contact Support")) {

            }
            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }
  /* Run flag should remain true */
  return retval;
}
