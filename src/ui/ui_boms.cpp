// #include <cstring>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <string>
#include <vector>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

/* Dropdown that returns selection */
void prj_search_dropdown(DataCache** cache, Prj*** selection ) {
    static std::string prj_name = "";
    static std::string old_prj_name = "\x01";
    static std::string prj_selection;
    static size_t prj_selection_idx = 0;
    static char **prjs = nullptr;
    static size_t nprjs = 0;

    if (ImGui::BeginCombo("##prj_select", prj_selection.c_str())) {
        ImGui::SetNextItemWidth(-FLT_MIN);
        if( ImGui::IsWindowAppearing() ) ImGui::SetKeyboardFocusHere();
        ImGui::InputText("##prj_select_search", &prj_name);

        if( prj_name != old_prj_name ){
            /* Free strings if already allocated */
            if( nullptr != prjs ){
                free_string_vec(prjs, nprjs);
                nprjs = 0;
                prjs = nullptr;
            }

            nprjs = cache_search_project_name(cache, prj_name.c_str(), &prjs);

            /* Overwrite old name; May cause memory leaks? */
            old_prj_name = prj_name;
        }

        ImGui::Separator();
        for( unsigned int i = 0; i < nprjs; i++ ){
            const bool is_selected = ( prj_selection_idx == i );
            if (ImGui::Selectable(prjs[i], is_selected)) {
              prj_selection_idx = i;
              uint64_t ipn = cache_get_prj_ipn_from_name(cache, prjs[i]);
              *selection = cache_get_prj(cache, ipn);
            }
            if( is_selected ){
                ImGui::SetItemDefaultFocus();
            }
        }
        ImGui::EndCombo();
    }

    if( nullptr != prjs && nprjs > 0  ){
        prj_selection = prjs[prj_selection_idx];
    }
    else {
        prj_selection = "No Results";
    }
}

void new_bom_window(bool* show_window, DataCache** cache) {
    if (!*show_window) return;

    static char bom_name[256] = "";
    static char bom_version[256] = "1.0.0";
    static char project_name[256] = "";
    static char project_version[256] = "";
    static char selected_project_name[256] = "";
    static uint64_t selected_project_ipn = 0;
    static bool project_selected = false;
    Prj **prj = nullptr;

    // BOM item fields
    static char item_ptype[256] = "";
    static char item_mpn[256] = "";
    static int item_quantity = 1;
    static uint64_t item_part_ipn = 0;
    static bool item_part_found = false;

    // Status messages
    static char status_message[512] = "";
    static bool show_status = false;
    static ImVec4 status_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("New BOM Window", show_window, ImGuiWindowFlags_NoCollapse)) {

        ImGui::SetWindowFocus("New BOM Window");

        ImGui::Text("BOM Information");
        ImGui::Separator();

        // BOM Name
        ImGui::InputText("BOM Name", bom_name, sizeof(bom_name));

        // BOM Version
        ImGui::InputText("BOM Version", bom_version, sizeof(bom_version));

        ImGui::Spacing();
        ImGui::Text("Project Selection");
        ImGui::Separator();

        // Project selection dropdown
        prj_search_dropdown(cache, &prj);

        // Project version input
        if (prj != nullptr) {
            prj_get_latest_version_name(prj, (char**)&project_version);
            ImGui::InputText("Project Version", project_version, sizeof(project_version));
        }

        ImGui::Spacing();
        ImGui::Text("BOM Items");
        ImGui::Separator();

        // BOM item input section
        ImGui::Text("Add BOM Item:");
        ImGui::InputText("Part Type", item_ptype, sizeof(item_ptype));
        ImGui::InputText("MPN", item_mpn, sizeof(item_mpn));
        ImGui::InputInt("Quantity", &item_quantity);

        // Search for part button
        ImGui::SameLine();
        if (ImGui::Button("Find Part")) {
            if (strlen(item_ptype) > 0 && strlen(item_mpn) > 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Searching for part: MPN='%s', Part Type='%s'", item_mpn, item_ptype);
                Part** found_part = cache_get_part_from_mpn(cache, item_ptype, item_mpn);
                if (found_part && *found_part) {
                    item_part_ipn = part_get_ipn(found_part);
                    item_part_found = true;
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Part found: MPN='%s', IPN=%lu", item_mpn, item_part_ipn);
                    snprintf(status_message, sizeof(status_message), "Part found: IPN %lu", item_part_ipn);
                    status_color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); // Green
                } else {
                    item_part_found = false;
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Part not found: MPN='%s', Part Type='%s'", item_mpn, item_ptype);
                    snprintf(status_message, sizeof(status_message), "Part not found: %s (%s)", item_mpn, item_ptype);
                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); // Red
                }
                show_status = true;
            } else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Find Part button clicked but missing part type or MPN");
            }
        }

        if (item_part_found) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Part IPN: %lu", item_part_ipn);
        }

        ImGui::Spacing();
        ImGui::Separator();

        // Action buttons
        ImGui::Spacing();

        // Create BOM button
        if (ImGui::Button("Create & Import BOM")) {
            y_log_message(Y_LOG_LEVEL_DEBUG, "Create & Import BOM button clicked");

            if (strlen(bom_name) == 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM creation failed: BOM name is empty");
                snprintf(status_message, sizeof(status_message), "Please enter a BOM name");
                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                show_status = true;
            } else if (!project_selected) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM creation failed: No project selected");
                snprintf(status_message, sizeof(status_message), "Please select a project");
                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                show_status = true;
            } else if (strlen(project_version) == 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM creation failed: Project version is empty");
                snprintf(status_message, sizeof(status_message), "Please enter a project version");
                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                show_status = true;
            } else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Creating BOM: name='%s', version='%s' for project '%s' version '%s'",
                             bom_name, bom_version, selected_project_name, project_version);

                // Get the selected project first (needed for BOM creation)
                Prj** selected_prj = cache_get_prj(cache, selected_project_ipn);
                if (selected_prj && *selected_prj) {
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Retrieved project with IPN %lu", selected_project_ipn);

                    // Create new BOM with project IPN
                    Bom** bom = new_bom(bom_name, (int32_t)selected_project_ipn);
                    if (nullptr != bom) {
                        y_log_message(Y_LOG_LEVEL_DEBUG, "BOM created successfully");

                        // Create BOM version
                        if (bom_new_version(bom, bom_version)) {
                            y_log_message(Y_LOG_LEVEL_DEBUG, "BOM version '%s' created successfully", bom_version);

                            // Add BOM to cache
                            if (cache_add_bom(cache, bom)) {
                                uint64_t bom_ipn = bom_get_ipn(bom);
                                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM added to cache with IPN %lu", bom_ipn);

                                // Add version to project if it doesn't exist
                                prj_add_version(selected_prj, project_version, "BOM Import");
                                y_log_message(Y_LOG_LEVEL_DEBUG, "Added/ensured project version '%s' exists", project_version);

                                // Add BOM to project version
                                if (prj_version_add_bom(selected_prj, project_version, bom_version, bom_ipn)) {
                                    y_log_message(Y_LOG_LEVEL_DEBUG, "BOM successfully added to project version");
                                    snprintf(status_message, sizeof(status_message), "BOM '%s' successfully imported to project '%s' version '%s'",
                                            bom_name, selected_project_name, project_version);
                                    status_color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);

                                    // Clear form
                                    memset(bom_name, 0, sizeof(bom_name));
                                    strcpy(bom_version, "1.0");
                                    memset(project_version, 0, sizeof(project_version));
                                    project_selected = false;
                                    selected_project_ipn = 0;
                                    memset(selected_project_name, 0, sizeof(selected_project_name));

                                } else {
                                    y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to add BOM to project version");
                                    snprintf(status_message, sizeof(status_message), "Failed to add BOM to project version");
                                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                                }
                            } else {
                                y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to add BOM to cache");
                                snprintf(status_message, sizeof(status_message), "Failed to add BOM to cache");
                                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                            }
                        } else {
                            y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to create BOM version '%s'", bom_version);
                            snprintf(status_message, sizeof(status_message), "Failed to create BOM version");
                            status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                        }
                    } else {
                        y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to create BOM with name '%s'", bom_name);
                        snprintf(status_message, sizeof(status_message), "Failed to create BOM");
                        status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                    }
                } else {
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to retrieve selected project with IPN %lu", selected_project_ipn);
                    snprintf(status_message, sizeof(status_message), "Failed to get selected project");
                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                }
                show_status = true;
            }
        }

        ImGui::SameLine();

        // Add Item to BOM button (for existing BOMs)
        if (ImGui::Button("Add Item to BOM") && item_part_found) {
            y_log_message(Y_LOG_LEVEL_DEBUG, "Add Item to BOM clicked - MPN='%s', IPN=%lu, quantity=%d",
                         item_mpn, item_part_ipn, item_quantity);
            // This would add an item to the currently selected BOM
            // For simplicity, we'll show a message that this feature could be expanded
            snprintf(status_message, sizeof(status_message), "Item adding feature - would add %s (IPN: %lu) qty: %d",
                    item_mpn, item_part_ipn, item_quantity);
            status_color = ImVec4(0.0f, 0.0f, 1.0f, 1.0f); // Blue
            show_status = true;
        }

        ImGui::SameLine();

        // // Refresh Projects button
        // if (ImGui::Button("Refresh Projects")) {
        //     y_log_message(Y_LOG_LEVEL_DEBUG, "Refresh Projects button clicked");
        //     projects_loaded = false;
        //     snprintf(status_message, sizeof(status_message), "Project list refreshed");
        //     status_color = ImVec4(0.0f, 1.0f, 1.0f, 1.0f); // Cyan
        //     show_status = true;
        // }

        // ImGui::SameLine();

        if (ImGui::Button("Close")) {
            *show_window = false;
        }

        // Status message display
        if (show_status) {
            ImGui::Spacing();
            ImGui::TextColored(status_color, "%s", status_message);
        }
    }

    ImGui::End();
}
#if 0
void new_bom_window_with_prj(bool* show_window, DataCache** cache, Prj** prj, char* project_version) {
    if (!*show_window) return;

    static char bom_name[256] = "";
    static char bom_version[256] = "1.0.0";
    static char project_name[256] = "";
    // static char project_version[256] = "";
    static char selected_project_name[256] = "";
    static uint64_t selected_project_ipn = 0;
    // static bool project_selected = false;

    // BOM item fields
    static char item_ptype[256] = "";
    static char item_mpn[256] = "";
    static int item_quantity = 1;
    static uint64_t item_part_ipn = 0;
    static bool item_part_found = false;

    // Status messages
    static char status_message[512] = "";
    static bool show_status = false;
    static ImVec4 status_color = ImVec4(1.0f, 1.0f, 1.0f, 1.0f);

    ImGui::SetNextWindowSize(ImVec2(600, 500), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("New BOM Window", show_window, ImGuiWindowFlags_NoCollapse)) {

        ImGui::SetWindowFocus("New BOM Window");

        ImGui::Text("BOM Information");
        ImGui::Separator();

        // BOM Name
        ImGui::InputText("BOM Name", bom_name, sizeof(bom_name));

        // BOM Version
        ImGui::InputText("BOM Version", bom_version, sizeof(bom_version));

        ImGui::Spacing();
        ImGui::Text("Project Selection");
        ImGui::Separator();

        // Project version input
        if (prj == nullptr) {
        	return;
        }

        ImGui::InputText("Project Version", project_version, sizeof(project_version));


        ImGui::Spacing();
        ImGui::Text("BOM Items");
        ImGui::Separator();

        // BOM item input section
        ImGui::Text("Add BOM Item:");
        ImGui::InputText("Part Type", item_ptype, sizeof(item_ptype));
        ImGui::InputText("MPN", item_mpn, sizeof(item_mpn));
        ImGui::InputInt("Quantity", &item_quantity);

        // Search for part button
        ImGui::SameLine();
        if (ImGui::Button("Find Part")) {
            if (strlen(item_ptype) > 0 && strlen(item_mpn) > 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Searching for part: MPN='%s', Part Type='%s'", item_mpn, item_ptype);
                Part** found_part = cache_get_part_from_mpn(cache, item_ptype, item_mpn);
                if (found_part && *found_part) {
                    item_part_ipn = part_get_ipn(found_part);
                    item_part_found = true;
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Part found: MPN='%s', IPN=%lu", item_mpn, item_part_ipn);
                    snprintf(status_message, sizeof(status_message), "Part found: IPN %lu", item_part_ipn);
                    status_color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f); // Green
                } else {
                    item_part_found = false;
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Part not found: MPN='%s', Part Type='%s'", item_mpn, item_ptype);
                    snprintf(status_message, sizeof(status_message), "Part not found: %s (%s)", item_mpn, item_ptype);
                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f); // Red
                }
                show_status = true;
            } else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Find Part button clicked but missing part type or MPN");
            }
        }

        if (item_part_found) {
            ImGui::TextColored(ImVec4(0.0f, 1.0f, 0.0f, 1.0f), "Part IPN: %lu", item_part_ipn);
        }

        ImGui::Spacing();
        ImGui::Separator();

        // Action buttons
        ImGui::Spacing();

        // Create BOM button
        if (ImGui::Button("Create & Import BOM")) {
            y_log_message(Y_LOG_LEVEL_DEBUG, "Create & Import BOM button clicked");

            if (strlen(bom_name) == 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM creation failed: BOM name is empty");
                snprintf(status_message, sizeof(status_message), "Please enter a BOM name");
                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                show_status = true;
            } else if (strlen(project_version) == 0) {
                y_log_message(Y_LOG_LEVEL_DEBUG, "BOM creation failed: Project version is empty");
                snprintf(status_message, sizeof(status_message), "Please enter a project version");
                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                show_status = true;
            } else {
                y_log_message(Y_LOG_LEVEL_DEBUG, "Creating BOM: name='%s', version='%s' for project '%s' version '%s'",
                             bom_name, bom_version, selected_project_name, project_version);

                // Create new BOM
                Bom** bom = new_bom(bom_name);
                if (nullptr != bom) {
                    y_log_message(Y_LOG_LEVEL_DEBUG, "BOM created successfully");

                    // Create BOM version
                    if (bom_new_version(bom, bom_version)) {
                        y_log_message(Y_LOG_LEVEL_DEBUG, "BOM version '%s' created successfully", bom_version);

                        // Add BOM to cache
                        if (cache_add_bom(cache, bom)) {
                            uint64_t bom_ipn = bom_get_ipn(bom);
                            y_log_message(Y_LOG_LEVEL_DEBUG, "BOM added to cache with IPN %lu", bom_ipn);

                            // Get the selected project
                            Prj** selected_prj = cache_get_prj(cache, selected_project_ipn);
                            if (selected_prj && *selected_prj) {
                                y_log_message(Y_LOG_LEVEL_DEBUG, "Retrieved project with IPN %lu", selected_project_ipn);

                                // Add version to project if it doesn't exist
                                prj_add_version(selected_prj, project_version, "BOM Import");
                                y_log_message(Y_LOG_LEVEL_DEBUG, "Added/ensured project version '%s' exists", project_version);

                                // Add BOM to project version
                                if (prj_version_add_bom(selected_prj, project_version, bom_version, bom_ipn)) {
                                    y_log_message(Y_LOG_LEVEL_DEBUG, "BOM successfully added to project version");
                                    snprintf(status_message, sizeof(status_message), "BOM '%s' successfully imported to project '%s' version '%s'",
                                            bom_name, selected_project_name, project_version);
                                    status_color = ImVec4(0.0f, 1.0f, 0.0f, 1.0f);

                                    // Clear form
                                    memset(bom_name, 0, sizeof(bom_name));
                                    strcpy(bom_version, "1.0");
                                    memset(project_version, 0, sizeof(project_version));
                                    selected_project_ipn = 0;
                                    memset(selected_project_name, 0, sizeof(selected_project_name));

                                } else {
                                    y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to add BOM to project version");
                                    snprintf(status_message, sizeof(status_message), "Failed to add BOM to project version");
                                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                                }
                            } else {
                                y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to retrieve selected project with IPN %lu", selected_project_ipn);
                                snprintf(status_message, sizeof(status_message), "Failed to get selected project");
                                status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                            }
                        } else {
                            y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to add BOM to cache");
                            snprintf(status_message, sizeof(status_message), "Failed to add BOM to cache");
                            status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                        }
                    } else {
                        y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to create BOM version '%s'", bom_version);
                        snprintf(status_message, sizeof(status_message), "Failed to create BOM version");
                        status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                    }
                } else {
                    y_log_message(Y_LOG_LEVEL_DEBUG, "Failed to create BOM with name '%s'", bom_name);
                    snprintf(status_message, sizeof(status_message), "Failed to create BOM");
                    status_color = ImVec4(1.0f, 0.0f, 0.0f, 1.0f);
                }
                show_status = true;
            }
        }

        ImGui::SameLine();

        // Add Item to BOM button (for existing BOMs)
        if (ImGui::Button("Add Item to BOM") && item_part_found) {
            y_log_message(Y_LOG_LEVEL_DEBUG, "Add Item to BOM clicked - MPN='%s', IPN=%lu, quantity=%d",
                         item_mpn, item_part_ipn, item_quantity);
            // This would add an item to the currently selected BOM
            // For simplicity, we'll show a message that this feature could be expanded
            snprintf(status_message, sizeof(status_message), "Item adding feature - would add %s (IPN: %lu) qty: %d",
                    item_mpn, item_part_ipn, item_quantity);
            status_color = ImVec4(0.0f, 0.0f, 1.0f, 1.0f); // Blue
            show_status = true;
            bom_version_add_item(Bom **ptr, const char *version, const char *ptype, uint64_t ipn, uint64_t q);
        }

        ImGui::SameLine();

        // // Refresh Projects button
        // if (ImGui::Button("Refresh Projects")) {
        //     y_log_message(Y_LOG_LEVEL_DEBUG, "Refresh Projects button clicked");
        //     projects_loaded = false;
        //     snprintf(status_message, sizeof(status_message), "Project list refreshed");
        //     status_color = ImVec4(0.0f, 1.0f, 1.0f, 1.0f); // Cyan
        //     show_status = true;
        // }

        // ImGui::SameLine();

        if (ImGui::Button("Close")) {
            *show_window = false;
        }

        // Status message display
        if (show_status) {
            ImGui::Spacing();
            ImGui::TextColored(status_color, "%s", status_message);
        }
    }

    ImGui::End();
}
//#if 0
#include <cstring>
#include <ctype.h>
#include <imgui.h>
#include <iterator>
#include <misc/cpp/imgui_stdlib.h>
#include <mutex>
#include <string>
#include <vector>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>
#include <ui/ui_boms.h>


#define NEWBOM_SPACING 250

void new_bom_window(bool *show, DataCache **cache){
    static Bom **bom = nullptr;

    /* Buffers for text input. Can also be used for santizing inputs */
	static char version[256] = {};
	static char name[1024] = {};
	static int nparts = 0;

    static std::vector<std::string> line_mpns;
    static std::vector<std::string> line_ptype;
    static std::vector<int> line_q;

    /* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;

	if( ImGui::Begin("New BOM Window", show, flags ) ){
		ImGui::Text("Enter BOM details below");
		ImGui::Separator();

		/* Text entry fields */
		ImGui::Text("BOM Name");
		ImGui::SameLine();
		ImGui::InputText("##newbom_name", name, (sizeof(name) - 1));

		ImGui::Text("Version");
		ImGui::SameLine();
		ImGui::InputText( "##newbom_version", version, sizeof(version) - 1, ImGuiInputTextFlags_CharsNoBlank );

		ImGui::Text("Number of Line Items");
		ImGui::SameLine();
		ImGui::InputInt("##newbom_lineitems", &nparts);


		/* Figure out what size the vectors should be */
		if( nparts > 0){
			line_mpns.resize(nparts);
            line_ptype.resize(nparts);
            line_q.resize(nparts);
        }

        /* Line item entries */
		std::vector<std::string>::iterator line_mpn_itr;
		std::vector<std::string>::iterator line_ptype_itr;
		std::vector<int>::iterator line_q_itr;
		line_mpn_itr = line_mpns.begin();
		line_ptype_itr = line_ptype.begin();
		line_q_itr = line_q.begin();

        std::string line_ptype_ident;
		std::string line_mpn_ident;
		std::string line_q_ident;

		for( unsigned
        }int i = 0; i < nparts; i++ ){
			line_ptype_ident = "##line_ptype" + std::to_string(i);
			line_mpn_ident = "##line_mpn" + std::to_string(i);
			line_q_ident = "##line_q" + std::to_string(i);

			ImGui::Text("#%d", i+1);

			ImGui::Text("#%d", i+1);
			ImGui::Text("Part Type");
			ImGui::SameLine();
			ImGui::InputText(line_ptype_ident.c_str(), &(*line_ptype_itr), ImGuiInputTextFlags_CharsNoBlank  );

			ImGui::Text("Manufacturer Part Number");
			ImGui::SameLine();
			ImGui::InputText(line_mpn_ident.c_str(), &(*line_mpn_itr), ImGuiInputTextFlags_CharsNoBlank  );

			ImGui::Text("Quantity");
			ImGui::SameLine();
			ImGui::InputInt(line_q_ident.c_str(), &(*line_q_itr));

			line_ptype_itr++;
			line_mpn_itr++;
			line_q_itr++;

		}

        /* Save and cancel buttons */
        if( ImGui::Button("Save", ImVec2(0,0)) ){
            bom = new_bom(name);

            /* Add new version to BOM */
            bom_new_version(bom, version);

            /* Add line items to BOM */
            for (int i = 0; i < nparts; i++) {
                Part ***part_vec = nullptr;
                size_t nresults = cache_search_ptype_part_mpn(cache, line_ptype[i].c_str(), line_mpns[i].c_str(), &part_vec);

                /* Should only get first occurrance, if it exists*/
                uint64_t ipn = (nresults > 0 && part_vec != nullptr) ? part_get_ipn(part_vec[0]) : 0;

                /* IPN of 0 is not valid; means it was not found */
                if( ipn != 0 ){
                    bom_version_add_item(bom, version, line_ptype[i].c_str(), ipn, line_q[i]);
                }
                if (nresults > 0 && part_vec != nullptr) {
                    free_part_vec(part_vec, nresults);
                }
            }

            if ( cache_add_bom(cache, bom) == 0 ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not add BOM to data storage");
            }

            /* Free data */
            line_ptype.clear();
            line_mpns.clear();
            memset(version, 0, 256);
            memset(name, 0, 1024);
            nparts = 0;
            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out BOM, finished writing");
            *show = false;
            return bom_get_version_len
        }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(0, 0))) {
          line_ptype.clear();
          line_mpns.clear();
          memset(version, 0, 256);
          memset(name, 0, 1024);
          nparts = 0;
          y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out BOM, exiting window");
          *show = false;
        }
    }
}

#endif

uint64_t new_bom_window_with_prj(bool* show_window, DataCache** cache, Prj** prj) {
    static Bom **bom = nullptr;
    uint64_t bom_ipn = 0;
    if( !*show_window ){
    	return 0;
    }

    /* Buffers for text input. Can also be used for santizing inputs */
	static char version[256] = "1.0.0"; /* Default version */
	static char name[1024] = {};
	static int nparts = 0;

    static std::vector<std::string> line_mpns;
    static std::vector<std::string> line_ptype;
    static std::vector<int> line_q;

    /* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;

	if( ImGui::Begin("New BOM Window", show_window, flags ) ){
        ImGui::SetWindowFocus("New BOM Window");

		ImGui::Text("Enter BOM details below");
		ImGui::Separator();

		/* Text entry fields */
		ImGui::Text("BOM Name");
		ImGui::SameLine();
		ImGui::InputText("##newbom_name", name, (sizeof(name) - 1));

		ImGui::Text("Version");
		ImGui::SameLine();
		ImGui::InputText( "##newbom_version", version, sizeof(version) - 1, ImGuiInputTextFlags_CharsNoBlank );

		ImGui::Text("Number of Line Items");
		ImGui::SameLine();
		ImGui::InputInt("##newbom_lineitems", &nparts);


		/* Figure out what size the vectors should be */
		if( nparts > 0){
			line_mpns.resize(nparts);
            line_ptype.resize(nparts);
            line_q.resize(nparts);
        }

        /* Line item entries */
		std::vector<std::string>::iterator line_mpn_itr;
		std::vector<std::string>::iterator line_ptype_itr;
		std::vector<int>::iterator line_q_itr;
		line_mpn_itr = line_mpns.begin();
		line_ptype_itr = line_ptype.begin();
		line_q_itr = line_q.begin();

        std::string line_ptype_ident;
		std::string line_mpn_ident;
		std::string line_q_ident;

		for( int i = 0; i < nparts; i++ ){
			line_ptype_ident = "##line_ptype" + std::to_string(i);
			line_mpn_ident = "##line_mpn" + std::to_string(i);
			line_q_ident = "##line_q" + std::to_string(i);

			ImGui::Text("#%d", i+1);
			ImGui::Text("Part Type");
			ImGui::SameLine();
			ImGui::InputText(line_ptype_ident.c_str(), &(*line_ptype_itr), ImGuiInputTextFlags_CharsNoBlank  );

			ImGui::Text("Manufacturer Part Number");
			ImGui::SameLine();
			ImGui::InputText(line_mpn_ident.c_str(), &(*line_mpn_itr), ImGuiInputTextFlags_CharsNoBlank  );

			ImGui::Text("Quantity");
			ImGui::SameLine();
			ImGui::InputInt(line_q_ident.c_str(), &(*line_q_itr));

			line_ptype_itr++;
			line_mpn_itr++;
			line_q_itr++;

		}

        /* Save and cancel buttons */
        if( ImGui::Button("Save", ImVec2(0,0)) ){
            int32_t prj_ipn = prj_get_ipn(prj);
            bom = new_bom(name, prj_ipn);

            /* Add new version to BOM */
            bom_new_version(bom, version);

            /* Add line items to BOM */
            for (int i = 0; i < nparts; i++) {
                Part ***part_vec = nullptr;
                size_t nresults = cache_search_ptype_part_mpn(cache, line_ptype[i].c_str(), line_mpns[i].c_str(), &part_vec);

                /* Should only get first occurrance, if it exists*/
                uint64_t ipn = (nresults > 0 && part_vec != nullptr) ? part_get_ipn(part_vec[0]) : 0;

                /* IPN of 0 is not valid; means it was not found */
                if( ipn != 0 ){
                    bom_version_add_item(bom, version, line_ptype[i].c_str(), ipn, line_q[i]);
                }
                if (nresults > 0 && part_vec != nullptr) {
                    free_part_vec(part_vec, nresults);
                }
            }

            bom_ipn = cache_add_bom(cache, bom);
            if ( bom_ipn == 0 ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not add BOM to data storage");
            }

            /* Free data */
            line_ptype.clear();
            line_mpns.clear();
            memset(version, 0, 256);
            memset(name, 0, 1024);
            nparts = 0;
            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out BOM, finished writing");
            *show_window = false;
            ImGui::End();
            return bom_ipn;

        }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(0, 0))) {
            line_ptype.clear();
            line_mpns.clear();
            memset(version, 0, 256);
            memset(name, 0, 1024);
            nparts = 0;
            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out BOM, exiting window");
            *show_window = false;
            bom_ipn = 0;
        }
		ImGui::End();
    }
    return bom_ipn;
}


#if 0

void edit_bom_window(bool *show, DataCache **cache){

}

#endif
