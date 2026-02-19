#include "imgui.h"
#include <misc/cpp/imgui_stdlib.h>
#include <string>
#include <ui/ui_users.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

static const ImGuiWindowFlags flags
	= ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

static const ImGuiChildFlags childflags = ImGuiChildFlags_Borders | ImGuiChildFlags_AlwaysAutoResize
                                        | ImGuiChildFlags_AutoResizeX | ImGuiChildFlags_AutoResizeY;

static const char* role_names[] = { "Guest", "Default", "Admin" };

enum AdminState {
	Unknown,
	Admin,
	NotAdmin
};

static AdminState admin_state   = Unknown;
static User***    user_list     = nullptr;
static size_t     user_count    = 0;
static bool       needs_refresh = true;

/* Selected user for edit/role/password operations */
static size_t selected_user_idx = 0;

/* Create user form buffers */
static std::string create_username;
static std::string create_email;
static std::string create_first;
static std::string create_last;
static std::string create_password;
static int         create_role = 1;

/* Edit user form buffers */
static std::string edit_first;
static std::string edit_last;
static std::string edit_email;

/* Role change */
static int edit_role = 0;

/* Password change */
static std::string pw_old;
static std::string pw_new;
static std::string pw_confirm;


static void refresh_user_list(DataCache** cache) {
	if ( user_list != nullptr ) {
		free_user_vec(user_list, user_count);
		user_list  = nullptr;
		user_count = 0;
	}
	User**** out  = &user_list;
	user_count    = cache_get_all_users(cache, out);
	needs_refresh = false;
}


static void create_user_popup(DataCache** cache) {
	if ( !ImGui::BeginPopupModal("Create User", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		return;
	}

	ImGui::InputText("Username", &create_username);
	ImGui::InputText("Email", &create_email);
	ImGui::InputText("First Name", &create_first);
	ImGui::InputText("Last Name", &create_last);
	ImGui::InputText("Password", &create_password, ImGuiInputTextFlags_Password);
	ImGui::Combo("Role", &create_role, role_names, IM_ARRAYSIZE(role_names));

	if ( ImGui::Button("Create") ) {
		if ( cache_create_user(cache, create_username.c_str(), create_email.c_str(),
		                       create_first.c_str(), create_last.c_str(), create_password.c_str(),
		                       create_role) ) {
			needs_refresh = true;
			create_username.clear();
			create_email.clear();
			create_first.clear();
			create_last.clear();
			create_password.clear();
			create_role = 1;
			ImGui::CloseCurrentPopup();
		}
		else {
			ImGui::OpenPopup("Create Error");
		}
	}
	ImGui::SameLine();
	if ( ImGui::Button("Cancel") ) {
		create_username.clear();
		create_email.clear();
		create_first.clear();
		create_last.clear();
		create_password.clear();
		create_role = 1;
		ImGui::CloseCurrentPopup();
	}

	if ( ImGui::BeginPopupModal("Create Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		ImGui::Text("Failed to create user.");
		ImGui::Spacing();
		ImGui::TextWrapped("The server rejected the request. "
		                   "Check that the username is unique and the server is reachable.");
		ImGui::Spacing();
		if ( ImGui::Button("OK") ) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	ImGui::EndPopup();
}


static void edit_user_popup(DataCache** cache) {
	if ( !ImGui::BeginPopupModal("Edit User", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		return;
	}

	ImGui::InputText("First Name", &edit_first);
	ImGui::InputText("Last Name", &edit_last);
	ImGui::InputText("Email", &edit_email);

	if ( ImGui::Button("Save") ) {
		/* Get the username from the selected user */
		User**      sel       = user_list[selected_user_idx];
		char**      uname_ptr = user_get_username(sel);
		std::string uname(*uname_ptr);
		free_string(uname_ptr);

		int32_t cur_role = user_get_role(sel);

		User** edited = new_user_ffi(uname.c_str(), edit_email.c_str(), edit_first.c_str(),
		                             edit_last.c_str(), cur_role);

		if ( cache_edit_user(cache, uname.c_str(), edited) ) {
			needs_refresh = true;
			ImGui::CloseCurrentPopup();
		}
		else {
			ImGui::OpenPopup("Edit Error");
		}
		free_user(edited);
	}
	ImGui::SameLine();
	if ( ImGui::Button("Cancel") ) {
		ImGui::CloseCurrentPopup();
	}

	if ( ImGui::BeginPopupModal("Edit Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		ImGui::Text("Failed to save user changes.");
		ImGui::Spacing();
		ImGui::TextWrapped("The server rejected the edit. "
		                   "Check that the server is reachable.");
		ImGui::Spacing();
		if ( ImGui::Button("OK") ) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	ImGui::EndPopup();
}


static void edit_role_popup(DataCache** cache) {
	if ( !ImGui::BeginPopupModal("Change Role", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		return;
	}

	ImGui::Combo("Role", &edit_role, role_names, IM_ARRAYSIZE(role_names));

	if ( ImGui::Button("Save") ) {
		User**      sel       = user_list[selected_user_idx];
		char**      uname_ptr = user_get_username(sel);
		std::string uname(*uname_ptr);
		free_string(uname_ptr);

		if ( cache_update_user_role(cache, uname.c_str(), edit_role) ) {
			needs_refresh = true;
			ImGui::CloseCurrentPopup();
		}
		else {
			ImGui::OpenPopup("Role Error");
		}
	}
	ImGui::SameLine();
	if ( ImGui::Button("Cancel") ) {
		ImGui::CloseCurrentPopup();
	}

	if ( ImGui::BeginPopupModal("Role Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		ImGui::Text("Failed to change user role.");
		ImGui::Spacing();
		ImGui::TextWrapped("The server rejected the role change. "
		                   "Check that the server is reachable.");
		ImGui::Spacing();
		if ( ImGui::Button("OK") ) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	ImGui::EndPopup();
}


static void change_password_popup(DataCache** cache) {
	if ( !ImGui::BeginPopupModal("Change Password", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		return;
	}

	ImGui::InputText("Old Password", &pw_old, ImGuiInputTextFlags_Password);
	ImGui::InputText("New Password", &pw_new, ImGuiInputTextFlags_Password);
	ImGui::InputText("Confirm Password", &pw_confirm, ImGuiInputTextFlags_Password);

	if ( ImGui::Button("Save") ) {
		if ( pw_new != pw_confirm ) {
			ImGui::OpenPopup("Password Error");
		}
		else {
			User**      sel       = user_list[selected_user_idx];
			char**      uname_ptr = user_get_username(sel);
			std::string uname(*uname_ptr);
			free_string(uname_ptr);

			if ( cache_change_user_password(cache, uname.c_str(), pw_old.c_str(),
			                                pw_new.c_str()) ) {
				needs_refresh = true;
				pw_old.clear();
				pw_new.clear();
				pw_confirm.clear();
				ImGui::CloseCurrentPopup();
			}
			else {
				ImGui::OpenPopup("Password Error");
			}
		}
	}
	ImGui::SameLine();
	if ( ImGui::Button("Cancel") ) {
		pw_old.clear();
		pw_new.clear();
		pw_confirm.clear();
		ImGui::CloseCurrentPopup();
	}

	if ( ImGui::BeginPopupModal("Password Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		ImGui::Text("Failed to change password.");
		ImGui::Spacing();
		ImGui::TextWrapped("Either the passwords do not match, the old password is incorrect, "
		                   "or the server is unreachable.");
		ImGui::Spacing();
		if ( ImGui::Button("OK") ) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	ImGui::EndPopup();
}


void show_users_view(DataCache** cache, WCSettings* settings, ImVec2 dimensions) {

	ImGui::BeginChild("Users", dimensions, childflags, flags);

	/* One-time admin check: GET /users/{username} requires AdminRole.
	 * If the call succeeds, the logged-in user is admin. */
	if ( admin_state == Unknown ) {
		std::string username     = settings->get_user_username();
		User**      current_user = cache_get_user(cache, username.c_str());
		if ( current_user != nullptr ) {
			admin_state = Admin;
			free_user(current_user);
		}
		else {
			admin_state = NotAdmin;
		}
	}

	if ( admin_state == NotAdmin ) {
		ImGui::Text("Insufficient Permissions");
		ImGui::TextWrapped("You must be an admin to manage users.");
		ImGui::EndChild();
		return;
	}

	/* Admin view */
	if ( needs_refresh ) {
		refresh_user_list(cache);
	}

	if ( ImGui::Button("Create User") ) {
		ImGui::OpenPopup("Create User");
	}

	ImGui::Spacing();
	ImGui::SeparatorText("Users");

	if ( ImGui::BeginTable("##user_table", 6,
	                       ImGuiTableFlags_Borders
	                           | ImGuiTableFlags_RowBg
	                           | ImGuiTableFlags_Resizable 
							   | ImGuiTableFlags_ScrollY
	                           | ImGuiTableFlags_NoSavedSettings
	                           | ImGuiTableFlags_HighlightHoveredColumn
							   | ImGuiTableFlags_SizingStretchProp ) ) {

		ImGui::TableSetupColumn("Username");
		ImGui::TableSetupColumn("First Name");
		ImGui::TableSetupColumn("Last Name");
		ImGui::TableSetupColumn("Email");
		ImGui::TableSetupColumn("Role");
		ImGui::TableSetupColumn("Actions", ImGuiTableColumnFlags_WidthFixed, 200.0f);
		ImGui::TableHeadersRow();

		for ( size_t i = 0; i < user_count; i++ ) {
			User** u = user_list[i];
			ImGui::TableNextRow();

			char**  uname_ptr = user_get_username(u);
			char**  fname_ptr = user_get_first_name(u);
			char**  lname_ptr = user_get_last_name(u);
			char**  email_ptr = user_get_email(u);
			int32_t role_val  = user_get_role(u);

			ImGui::TableNextColumn();
			ImGui::Text("%s", *uname_ptr);

			ImGui::TableNextColumn();
			ImGui::Text("%s", *fname_ptr);

			ImGui::TableNextColumn();
			ImGui::Text("%s", *lname_ptr);

			ImGui::TableNextColumn();
			ImGui::Text("%s", *email_ptr);

			ImGui::TableNextColumn();
			if ( role_val >= 0 && role_val < (int32_t)IM_ARRAYSIZE(role_names) ) {
				ImGui::Text("%s", role_names[role_val]);
			}
			else {
				ImGui::Text("Unknown");
			}

			ImGui::TableNextColumn();
			ImGui::PushID((int)i);
			if ( ImGui::SmallButton("Edit") ) {
				selected_user_idx = i;
				edit_first        = std::string(*fname_ptr);
				edit_last         = std::string(*lname_ptr);
				edit_email        = std::string(*email_ptr);
				ImGui::OpenPopup("Edit User");
			}
			ImGui::SameLine();
			if ( ImGui::SmallButton("Role") ) {
				selected_user_idx = i;
				edit_role         = role_val;
				ImGui::OpenPopup("Change Role");
			}
			ImGui::SameLine();
			if ( ImGui::SmallButton("Password") ) {
				selected_user_idx = i;
				pw_old.clear();
				pw_new.clear();
				pw_confirm.clear();
				ImGui::OpenPopup("Change Password");
			}
			ImGui::SameLine();
			if ( ImGui::SmallButton("Delete") ) {
				selected_user_idx = i;
				ImGui::OpenPopup("Delete User");
			}

			edit_user_popup(cache);
			edit_role_popup(cache);
			change_password_popup(cache);

			ImGui::PopID();

			free_string(uname_ptr);
			free_string(fname_ptr);
			free_string(lname_ptr);
			free_string(email_ptr);
		}

		ImGui::EndTable();
	}

	create_user_popup(cache);

	ImGui::EndChild();
}
