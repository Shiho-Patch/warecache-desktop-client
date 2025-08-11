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
    if (show_server_settings) {
        int retval = server_settings_window(&show_server_settings, cache, settings);
        if( retval < 0) {
            y_log_message(Y_LOG_LEVEL_ERROR, "Could not connect to server with changed settings");
        }
        else if (retval > 0 ) {
            y_log_message(Y_LOG_LEVEL_INFO, "Updated server connection string");

        }
    }

    if (ImGui::BeginMenuBar())
    {
        if( ImGui::BeginMenu("File")) {
            /* File Menu */
            if (ImGui::MenuItem("New Part")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "New Part menu clicked");
                show_new_part_window = true;
            }
            else if (ImGui::MenuItem("New BOM")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "New BOM menu clicked");
                show_new_bom_window = true;
            }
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
            if (ImGui::MenuItem("Edit Project")) {

            }
            else if (ImGui::MenuItem("Edit Part")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Edit Part menu clicked");
            }
            else if (ImGui::MenuItem("Application Settings")) {

            }
            ImGui::EndMenu();
        }

        /* View Menu */
        if (ImGui::BeginMenu("View")) {
            if (ImGui::MenuItem("Project View")) {
                *view = project_view;
            }
            else if (ImGui::MenuItem("Part View")) {
                *view = part_view;
            }
            else if (ImGui::MenuItem("Inventory View")) {
                *view = inventory_view;
            }
            ImGui::EndMenu();
        }

        /* Network Menu */
        if (ImGui::BeginMenu("Network")) {
            if (ImGui::MenuItem("Connect")) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Clicked Network->connect");
            }
            else if (ImGui::MenuItem("Server Settings")) {
                show_server_settings = true;
            }
            // else if (ImGui::MenuItem("Server Status")) {

            // }
            ImGui::EndMenu();
        }

        /* Help Menu */
        if (ImGui::BeginMenu("Help")) {
            if (ImGui::MenuItem("About")) {

            }
            else if (ImGui::MenuItem("Documentation")) {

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
