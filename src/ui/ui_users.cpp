#include "imgui.h"
#include <misc/cpp/imgui_stdlib.h>
#include <string>
#include <ui/ui_users.h>
#include <yder.h>
#include <ui/ui_utils.h>

const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration \
                    | ImGuiWindowFlags_NoMove \
                    | ImGuiWindowFlags_NoCollapse;

const ImGuiChildFlags childflags = ImGuiChildFlags_Borders \
                    | ImGuiChildFlags_AlwaysAutoResize \
                    | ImGuiChildFlags_AutoResizeX \
                    | ImGuiChildFlags_AutoResizeY;


static bool login_state = false;

static void login_display(DataCache** cache, WCSettings* settings);

void show_users_view(DataCache** cache, WCSettings* settings, ImVec2 dimensions) {

	ImGui::BeginChild("Users", dimensions, childflags, flags);
	if ( !login_state ) {
		login_display(cache, settings);
    }
    ImGui::EndChild();
}


static void login_display(DataCache** cache, WCSettings* settings) {
    static bool first_run = true;
	static std::string username;
	static std::string password = "";

	if ( first_run ) {
		username = settings->get_user_username();
		first_run = false;
    }
	ImGui::SeparatorText("Login");
	if ( ImGui::BeginTable("##login_input", 2, ImGuiTableFlags_None) ) {

        ImGui::TableSetupColumn("##UsernameEntryColumn", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("##PasswordEntryColumn", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthStretch);

		ImGui::TableNextRow();
		ImGui::TableSetColumnIndex(0);

		ImGui::Text("Username");

		ImGui::TableSetColumnIndex(1);
		ImGui::Text("Password");

		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
		ImGui::InputText("##UsernameEntry", &username, ImGuiInputTextFlags_None);

		ImGui::TableSetColumnIndex(1);
		ImGui::InputText("##PasswordEntry", &password, ImGuiInputTextFlags_Password);


		ImGui::EndTable();
	}

	if ( ImGui::Button("Login") ) {
		/* Not really anything to do right now, but can save the username at least */
		if (cache_login( cache, username.c_str(), password.c_str() ) ) {
			y_log_message(Y_LOG_LEVEL_INFO, "Login succeeded for username: %s", username.c_str());
			/* TODO: Fix this to not be so poor security wise.
			 * Not ideal, should be storing the JWT or something instead. */
			settings->set_user_token(password);
			password = "";
		}
		else {
			y_log_message(Y_LOG_LEVEL_INFO, "Login failed for username: %s", username.c_str());
			/* Clear out password, no longer needed since was wrong */
			password = "";
		}



		/* Save username */
		settings->set_user_username(username);

		first_run = true;
    }

}
