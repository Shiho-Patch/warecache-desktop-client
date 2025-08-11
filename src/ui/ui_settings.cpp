#include "imgui.h"
#include <string>
#include <ui/ui_settings.h>

#define SETTINGS_SPACING    250


int server_settings_window(bool* show, DataCache*** cache, WCSettings* settings) {

    static bool first_run = true;

    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize
                             | ImGuiWindowFlags_NoCollapse \
                             | ImGuiWindowFlags_NoSavedSettings
                             | ImGuiWindowFlags_NoCollapse;
    const uint64_t maxprjs = 256;   // 32768;
    const uint64_t maxboms = 256;   // 32768;
    const uint64_t maxptypes = 256; // 32768;

    static char server_address[256] = {'\0'};
    static char server_port_string[7] = {'\0'};
    static unsigned int server_port = 443;
    static bool enable_https = true;

    if( first_run ) {
        strncpy(server_address, settings->get_server_name().c_str(), 255);
        std::string port_string = std::to_string(settings->get_server_port());
        strncpy(server_port_string, port_string.c_str(), 6);
        enable_https = settings->get_server_https();
        first_run = false;
    }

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

            /* Write to settings, settings file */
            settings->set_server_name(server_address);
            settings->set_server_port(server_port);
            settings->set_server_https(enable_https);
            settings->write();

            static ConfigFfi server_cfg = settings->get_server_cfg();

            if( api_check_server_static(&server_cfg) ){
                y_log_message(Y_LOG_LEVEL_DEBUG, "Able to connect to new server: %s:%d", server_address, server_port);

                cache_update_cfg(*cache, &server_cfg);
                cache_mark_clear(*cache);

            }
            else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Unable to connect to new server: %s:%d", server_address, server_port);
                retval = -1;
            }

            memset(server_address, 0, 256);
            memset(server_port_string, 0, 7);
            *show = false;
            first_run = true;
        }

        ImGui::SameLine();

        if( ImGui::Button("Cancel")  ) {

            memset(server_address, 0, 256);
            memset(server_port_string, 0, 7);
            *show = false;
            first_run = true;
        }

        ImGui::End();
    }

    return retval;
}