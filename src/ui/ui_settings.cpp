#include "imgui.h"
#include <string>
#include <ui/ui_settings.h>

#define SETTINGS_SPACING    250


int server_settings_window(bool* show, DataCache*** cache) {
    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize
                             | ImGuiWindowFlags_NoCollapse \
                             | ImGuiWindowFlags_NoSavedSettings
                             | ImGuiWindowFlags_NoCollapse;
    const uint64_t maxprjs = 256;   // 32768;
    const uint64_t maxboms = 256;   // 32768;
    const uint64_t maxptypes = 256; // 32768;

    static char server_address[256] = "warecache.com";
    static char server_port_string[7] = "8118\0";
    static unsigned int server_port = 8118;
    static bool enable_https = true;

    int retval = 0;

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));
    if( ImGui::Begin("Server Settings", show, flags) ) {
		ImGui::SetWindowFocus("Server Settings");

        ImGui::Text("Server Name");
        ImGui::SameLine(SETTINGS_SPACING);
        ImGui::InputText("##server_name_setting", server_address, 255, ImGuiInputTextFlags_CharsNoBlank);

        ImGui::Text("Server Port");
        ImGui::SameLine(SETTINGS_SPACING);
		ImGui::InputText("##newpart_stock", server_port_string, 6, ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_CharsDecimal );

        ImGui::Checkbox("Enable HTTPS", &enable_https);


        if( ImGui::Button("Save")  ) {
            unsigned int server_port_temp = atoi(server_port_string);
            if (server_port_temp != 0 ) {
                server_port = server_port_temp;
            }
            static ConfigFfi server_cfg = {
                .https = enable_https,
                .base_url = server_address,
                .port = server_port,
                .version = "v1"
            };


            if( api_check_server_static(&server_cfg) ){
                y_log_message(Y_LOG_LEVEL_DEBUG, "Able to connect to new server: %s:%d", server_address, server_port);

                /* Free old cache */
                DataCache** tmp_cache = new_cache(&server_cfg, maxprjs, maxboms, maxptypes);
                if( init_cache(tmp_cache) ){
                    free_cache(*cache);
                    *cache = tmp_cache;
                    retval = 1;
                }
                else {
                    /* Bad return */
                    y_log_message(Y_LOG_LEVEL_ERROR, "Was not able to create new cache");
                    retval = -2;
                }

            }
            else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Unable to connect to new server: %s:%d", server_address, server_port);
                retval = -1;
            }

            memset(server_address, 0, 256);
            memset(server_port_string, 0, 256);
            server_port = 8118;
            enable_https = true;
            snprintf(server_address, 255, "warecache.com");
            snprintf(server_port_string, 6, "8118");

            *show = false;
        }

        if( ImGui::Button("Cancel")  ) {

            memset(server_address, 0, 256);
            memset(server_port_string, 0, 256);
            server_port = 8118;
            enable_https = true;
            snprintf(server_address, 255, "warecache.com");
            snprintf(server_port_string, 6, "8118");
            *show = false;
        }

        ImGui::End();
    }

    return retval;
}