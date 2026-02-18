#include "imgui.h"
#include "misc/cpp/imgui_stdlib.h"
#include <ui/ui_login.h>
#include <string>
#include <yder.h>


void login_popup(DataCache** cache, WCSettings* settings, bool* login_status){
	static bool first_run = true;
	static std::string server_address = "app.warecache.com";
	static unsigned int server_port = 443;
	static std::string server_port_string;
	static bool server_https = true;
	static std::string username = "\0";
	static std::string password = "\0";

	if ( first_run ) {
		username = settings->get_user_username();
		// TODO: Need to change this storage, since it is not great
		password = settings->get_user_token();
		server_port = settings->get_server_port();
		server_port_string = std::to_string(server_port);

		server_address = settings->get_server_name();
		server_https = settings->get_server_https();
		first_run = false;
	}

	// Atomic bool read — no lock, safe to call every frame
	bool logged_in = cache_check_login(cache);

	if( !logged_in ){
		*login_status = false;
		ImGui::OpenPopup("Login");
		ImGui::SetNextWindowSize(ImVec2(400, 0));
		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(30, 20));
		if(ImGui::BeginPopupModal("Login", NULL, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove) ){

			ImGui::PushItemWidth(-1);

			ImGui::SeparatorText("Server");
			ImGui::InputTextWithHint("##server_url", "server address", &server_address, ImGuiInputTextFlags_CharsNoBlank);
			ImGui::InputTextWithHint("##server_port", "server port", &server_port_string, ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_CharsDecimal);
		 	ImGui::Checkbox("Enable HTTPS", &server_https);
			ImGui::SeparatorText("Credentials");
			ImGui::InputTextWithHint("##UsernameEntry", "username", &username);
			ImGui::InputTextWithHint("##PasswordEntry", "password", &password, ImGuiInputTextFlags_Password);

			ImGui::PopItemWidth();

			ImGui::Spacing();

			// Center login and cancel buttons
			float button_width = 80.0f;
			float total_width = button_width * 2 + ImGui::GetStyle().ItemSpacing.x;
			ImGui::SetCursorPosX((ImGui::GetWindowSize().x - total_width) * 0.5f);

			if( ImGui::Button("login", ImVec2(button_width, 0))) {
	   			unsigned int server_port_temp = atoi(server_port_string.c_str());
	            if (server_port_temp != 0 ) {
	                server_port = server_port_temp;
	            }

	            /* Write to settings, settings file */
	            settings->set_server_name(server_address);
	            settings->set_server_port(server_port);
	            settings->set_server_https(server_https);
	            settings->write();

	            static ConfigFfi server_cfg = settings->get_server_cfg();

	            if( api_check_server_static(&server_cfg) ){
	                y_log_message(Y_LOG_LEVEL_DEBUG, "Able to connect to new server: %s:%d", server_address.c_str(), server_port);

	                cache_update_cfg(cache, &server_cfg);
	                cache_mark_clear(cache);

	            }
	            else {
	                y_log_message(Y_LOG_LEVEL_DEBUG, "Unable to connect to new server: %s:%d", server_address.c_str(), server_port);
	            }

				if ( !cache_login(cache, username.c_str(), password.c_str()) ) {
					y_log_message(Y_LOG_LEVEL_WARNING,
					              "Was not able to login to server connection. Check your credentials");
				} else {
					settings->set_user_username(username);
					settings->write();
				}

				ImGui::CloseCurrentPopup();
				*login_status = cache_check_login(cache);
			}
			ImGui::SameLine();
			if( ImGui::Button("cancel", ImVec2(button_width, 0))){
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}
		ImGui::PopStyleVar();
	}
	else {
		*login_status = true;
	}
}
