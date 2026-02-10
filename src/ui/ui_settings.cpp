#include "imgui.h"
#include "ui/ui_view_settings.h"
#include <string>
#include <ui/ui_settings.h>
#include <yder.h>

#define SETTINGS_SPACING    250.0f

static int server_settings(DataCache*** cache, WCSettings* settings);
static void log_settings(WCSettings* settings);
static void ui_settings(WCSettings* settings);



const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration \
                    | ImGuiWindowFlags_NoMove \
                    | ImGuiWindowFlags_NoCollapse;

const ImGuiChildFlags childflags = ImGuiChildFlags_Borders \
                    | ImGuiChildFlags_AlwaysAutoResize \
                    | ImGuiChildFlags_AutoResizeX \
                    | ImGuiChildFlags_AutoResizeY;

const ImGuiComboFlags comboflags = ImGuiComboFlags_HeightRegular |ImGuiComboFlags_WidthFitPreview;


void show_settings_view(DataCache*** cache, WCSettings* settings, ImVec2 dimensions) {

	ImGui::BeginChild("Settings", dimensions, childflags, flags);
	ImGui::SeparatorText("Server");
	server_settings(cache, settings);
	ImGui::SeparatorText("Log");
	log_settings(settings);
	ImGui::SeparatorText("UI");
	ui_settings(settings);
	ImGui::EndChild();
}

static int server_settings(DataCache*** cache, WCSettings* settings) {

    static bool first_run = true;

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


	ImGui::BeginChild("Server Settings", ImVec2(ImGui::GetWindowWidth() - (ImGui::GetFontSize()), 0), childflags, flags);
	if ( ImGui::BeginTable("##server_settings", 2, ImGuiTableFlags_None) ) {
        ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed, SETTINGS_SPACING);
        ImGui::TableSetupColumn("##Selection", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
		
        ImGui::Text("Server Name");
        ImGui::TableSetColumnIndex(1);
        ImGui::InputText("##server_name_setting", server_address, 255, ImGuiInputTextFlags_CharsNoBlank);
		ImGui::TableNextRow();

        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Server Port");
        ImGui::TableSetColumnIndex(1);
		ImGui::InputText("##newpart_stock", server_port_string, 6, ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_CharsDecimal );

        ImGui::Checkbox("Enable HTTPS", &enable_https);

		ImGui::EndTable();
	}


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
        first_run = true;
    }

    ImGui::EndChild();

	return retval;
}

static const char* log_output_strings[] = { "File", "Console", "Syslog", "Journald" };
static const char* log_level_strings[] = { "Debug", "Info", "Warning", "Error" };

static size_t log_setting_to_level(uint32_t level) {
    size_t setting;
    uint32_t default_level = get_default_settings().get_log_level();
	switch ( level ) {
		case Y_LOG_LEVEL_DEBUG:
			setting = 0;
			break;
		case Y_LOG_LEVEL_INFO:
			setting = 1;
            break;
		case Y_LOG_LEVEL_WARNING:
			setting = 2;
            break;
		case Y_LOG_LEVEL_ERROR:
			setting = 3;
            break;
        default:
			setting = default_level;
	}

	return setting;
}

static uint16_t level_to_log_setting(size_t level) {
	uint16_t setting;
	uint16_t default_level = get_default_settings().get_log_level();
	switch ( level ) {
		case 0:
			setting = Y_LOG_LEVEL_DEBUG;
			break;
		case 1:
			setting = Y_LOG_LEVEL_INFO;
			break;
		case 2:
			setting = Y_LOG_LEVEL_WARNING;
			break;
		case 3:
			setting = Y_LOG_LEVEL_ERROR;
			break;
		default:
			setting = default_level;
	}

	return setting;
}


static size_t log_setting_to_output(uint32_t output) {
    size_t setting;
    uint32_t default_output = get_default_settings().get_log_output();
	switch ( output ) {
        case Y_LOG_MODE_CONSOLE:
            setting = 1;
			break;
        case Y_LOG_MODE_SYSLOG:
            setting = 2;
            break;
        case Y_LOG_MODE_FILE:
            setting = 0;
            break;
		case Y_LOG_MODE_JOURNALD:
			setting = 3;
            break;
        default:
            setting = default_output;
    }

	return setting;
}

static uint32_t output_to_log_setting(size_t output) {
	uint32_t setting;
	uint32_t default_output = get_default_settings().get_log_output();
	switch ( output ) {
		case 1:
			setting = Y_LOG_MODE_CONSOLE;
			break;
		case 2:
			setting = Y_LOG_MODE_SYSLOG;
			break;
		case 0:
			setting = Y_LOG_MODE_FILE;
			break;
		case 3:
			setting = Y_LOG_MODE_JOURNALD;
			break;
		default:
			setting = default_output;
	}

	return setting;
}


static void log_settings(WCSettings* settings) {
	static bool first_run = true;

	static size_t output_selection = 0;
	static const char* log_output_selection = nullptr;

	static size_t      level_selection     = 0;
	static const char* log_level_selection = nullptr;

	if ( first_run ) {
		output_selection = log_setting_to_output(settings->get_log_output());
		level_selection  = log_setting_to_level(settings->get_log_level());

		first_run = false;
    }

	log_output_selection = log_output_strings[output_selection];
	log_level_selection  = log_level_strings[level_selection];


	ImGui::BeginChild("Log Settings", ImVec2(ImGui::GetWindowWidth() - (ImGui::GetFontSize()), 0), childflags, flags);
    if ( ImGui::BeginTable("##log_output_setting", 2, ImGuiTableFlags_None) ) {
        ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed, SETTINGS_SPACING);
        ImGui::TableSetupColumn("##Selection", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Log Output");
        
        ImGui::TableSetColumnIndex(1);
		if ( ImGui::BeginCombo("##log_output_combo", log_output_selection, comboflags) ) {
			for ( size_t i = 0; i < IM_ARRAYSIZE(log_output_strings); i++ ) {
                const bool is_selected = (output_selection == i);
                if ( ImGui::Selectable(log_output_strings[i], is_selected) ) {
                    output_selection = i;
                }
                if ( is_selected ) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
		}

		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
        ImGui::Text("Log Level");

        ImGui::TableSetColumnIndex(1);
		if ( ImGui::BeginCombo("##log_level_combo", log_level_selection, comboflags) ) {
			for ( size_t i = 0; i < IM_ARRAYSIZE(log_level_strings); i++ ) {
				const bool is_selected = (level_selection == i);
				if ( ImGui::Selectable(log_level_strings[i], is_selected) ) {
					level_selection = i;
				}
                if ( is_selected ) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
		}


		ImGui::EndTable();
    }

    if ( ImGui::Button("Save") ) {
        /* Convert back and save*/

        settings->set_log_output(output_to_log_setting(output_selection));
        settings->set_log_level(level_to_log_setting(level_selection));
        first_run = true;
    }
    ImGui::EndChild();
}

static const char* view_strings[] = { "Dashboard", "Project", "Part", "Inventory", "User" };
static void ui_settings(WCSettings* settings) {
	static bool first_run = true;

	static enum view_type      view_selection;
	static const char* view_string_selection = nullptr;



	if ( first_run ) {
        view_selection = settings->get_default_view();
		first_run = false;
	}

    view_string_selection = view_strings[(size_t)view_selection];

    ImGui::BeginChild("UI Settings", ImVec2(ImGui::GetWindowWidth() - (ImGui::GetFontSize()), 0), childflags, flags);
    if ( ImGui::BeginTable("##log_output_setting", 2, ImGuiTableFlags_None) ) {
        ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed, SETTINGS_SPACING);
        ImGui::TableSetupColumn("##Selection", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::Text("Default View");

        ImGui::TableSetColumnIndex(1);
        if ( ImGui::BeginCombo("##log_output_combo", view_string_selection, comboflags) ) {
            for ( size_t i = 0; i < IM_ARRAYSIZE(view_strings); i++ ) {
                const bool is_selected = (view_selection == i);
                if ( ImGui::Selectable(view_strings[i], is_selected) ) {
                    view_selection = (view_type)i;
                }
                if ( is_selected ) {
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::EndTable();
    }

    if ( ImGui::Button("Save") ) {
		/* Convert back and save*/
		settings->set_default_view(view_selection);
		first_run = true;
	}
	ImGui::EndChild();
}