/*
 * 	SPDX-FileCopyrightText: 2024 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "wc-api/wc-api-cpp.h"
#include <string>
#include <ui/ui_boms.h>
#include <ui/ui_import.h>
#include <ui/ui_prjs.h>
#include <ui/ui_utils.h>
#include <utils.h>
#include <vector>
#include <yder.h>

#define NEWPRJ_SPACING 250

void new_prj_window(bool* show, DataCache** cache){
    static Prj **prj = nullptr;

    /* Buffers for text input. Can also be used for santizing inputs */
    static char version[256] = {};
    static char author[512] = {};
    static char pn[512] = {};
    static char name[1024] = {};
    static unsigned int nsubprj = 0;
    static unsigned int nboms = 0;

    static std::vector<unsigned int> bom_ipns;
    static std::vector<std::string> bom_versions;
    static std::vector<unsigned int> subprj_ipns;
    static std::vector<std::string> subprj_versions;
    static std::vector<unsigned int> subprj_q;

    /* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

    const ImGuiWindowFlags flags =  ImGuiWindowFlags_AlwaysAutoResize | \
									ImGuiWindowFlags_NoCollapse | \
									ImGuiWindowFlags_NoSavedSettings;

    const ImGuiTableFlags table_flags = ImGuiTableFlags_NoBordersInBody |
										ImGuiTableFlags_SortTristate;

	if( ImGui::Begin("New Project Window", show, flags ) ){
		ImGui::SetWindowFocus("New Project Window");
		if( ImGui::BeginTable("##new_prj_window_table", 2, table_flags) ){
			ImGui::TableSetupColumn("##Description", ImGuiTableColumnFlags_None);
			ImGui::TableSetupColumn("##EntryField", ImGuiTableColumnFlags_None);
			imgui_LockTableLayoutWithMinColumnWidth(300);

			ImGui::TableNextRow();

			/* Text entry fields */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Project Name");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_name", name, (sizeof(name) - 1));
			ImGui::TableNextRow();


			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Part Number");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_pn", pn, sizeof(pn) - 1);
			ImGui::TableNextRow();

			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Author");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_author", author, sizeof( author ) - 1);
			// ImGui::TableNextRow();

			// ImGui::TableSetColumnIndex(0);
			// ImGui::Text("Version");
			// ImGui::TableSetColumnIndex(1);
			// ImGui::InputText("##newprj_version", version, sizeof( version) - 1, ImGuiInputTextFlags_CharsNoBlank);
			// ImGui::TableNextRow();

			// /* Display added BOMs */
			// ImGui::TableNextRow();
			// ImGui::Text("Project BOMs");
			// if( nboms == 0 ){
			// 	ImGui::Text("No BOMs assigned to project");
			// }
			// else {
			// 	for( unsigned int i = 0; i < nboms; i++ ){
			// 		ImGui::Text("IPN: %u | Version %s", bom_ipns[i], remove_escape_char((char*)bom_versions[i].c_str(), bom_versions[i].length()));
			// 	}
			// }

			// /* Display added Subprojects */
			// ImGui::Text("Subprojects");
			// if( nsubprj == 0 ){
			// 	ImGui::Text("No Subprojects assigned to project");
			// }
			// else {
			// 	for( unsigned int i = 0; i < nsubprj; i++ ){
			// 		ImGui::Text("IPN: %u | Version %s | Quantity: %u", subprj_ipns[i], remove_escape_char((char*)subprj_versions[i].c_str(), subprj_versions[i].length()), subprj_q[i]);
			// 	}
			// }

			// /* Add new subproject */
			// static std::string subprj_name = ""; /* Search string for bom name */
			// static std::string old_subprj_name = ""; /* Used for checking if need to update */
			// static std::string subprj_selection; /* Selection string for dropdown */
			// static unsigned int subprj_selection_idx = 0; /* Selection index */
			// static unsigned int nsubprj_strs = 0; /* Number of subprojects used */
			// static char** subprjs = nullptr;	/* strings for subproject names */
			// ImGui::Text("Subproject Name");
			// ImGui::SameLine();
			// ImGui::InputText("##newprj_subprj_name_search", &subprj_name);

			// /* If text is available, and different than old, then search for items */
			// if( subprj_name != old_subprj_name ){
			// 	/* Free strings if already allocated */
			// 	if( nullptr != subprjs ){
			// 		for( unsigned int i = 0; i < nsubprj_strs; i++ ){
			// 			free( subprjs[i] );
			// 			subprjs[i] = nullptr;
			// 		}
			// 		nsubprj_strs = 0;
			// 		subprjs = nullptr;
			// 	}

			// 	nsubprj_strs = cache_search_project_name(cache, subprj_name.c_str(), &subprjs);

			// 	/* Overwrite old name; May cause memory leaks? */
			// 	old_subprj_name = subprj_name;
			// }

			// /* Display dropdown selection for subproject to use */
			// if( ImGui::BeginCombo("##newprj_subprj_select", subprj_selection.c_str() ) ){
			// 	for( unsigned int i = 0; i < nsubprj_strs; i++ ){
			// 		const bool is_selected = ( subprj_selection_idx == i );
			// 		if( ImGui::Selectable( subprjs[i], is_selected ) ){
			// 			subprj_selection_idx = i;
			// 		}
			// 		if( is_selected ){
			// 			ImGui::SetItemDefaultFocus();
			// 		}
			// 	}
			// 	ImGui::EndCombo();
			// }

			// if( nullptr != subprjs && nsubprj_strs > 0  ){
			// 	subprj_selection = subprjs[subprj_selection_idx];
			// }
			// else {
			// 	subprj_selection = "No Results";
			// }

			// /* Button to add new Subproject */
			// if( nsubprj_strs > 0 && ImGui::Button("Add Subproject", ImVec2(0,0)) ){
			// 	if( nullptr != subprjs ) {
			// 		/* Split strings */
			// 		char * subprj_ptr = nullptr;
			// 		subprj_ptr = strtok( (char*)subprj_selection.c_str(), ":" );
			// 		y_log_message(Y_LOG_LEVEL_DEBUG, "Strtok 1: %s\n", subprj_ptr);

			// 		/* Add Subproject to vectors */
			// 		subprj_ptr = strtok( nullptr, ":");
			// 		y_log_message(Y_LOG_LEVEL_DEBUG, "Strtok 2: %s\n", subprj_ptr);
			// 		subprj_ipns.push_back( atoi(subprj_ptr) );

			// 		subprj_ptr = strtok( nullptr, ":" );
			// 		y_log_message(Y_LOG_LEVEL_DEBUG, "Strtok 3: %s\n", subprj_ptr);
			// 		std::string version_tmp;
			// 		version_tmp.assign(subprj_ptr);
			// 		y_log_message(Y_LOG_LEVEL_DEBUG, "Copied string: %s\n", version_tmp.c_str());
			// 		subprj_versions.push_back(version_tmp);

			// 		nsubprj++;
			// 		y_log_message(Y_LOG_LEVEL_INFO, "nsubprjs in project: %u\n", nsubprj);
			// 		y_log_message(Y_LOG_LEVEL_INFO, "Subproject ipn appended at %u: prj:%u:%s\n", nsubprj,  subprj_ipns.back(), subprj_versions.back().c_str());

			// 	}
			// 	/* Free strings if already allocated */
			// 	if( nsubprj_strs > 0 && nullptr != subprjs ){
			// 		for( unsigned int i = 0; i < nsubprj_strs; i++ ){
			// 			free( subprjs[i] );
			// 			subprjs[i] = nullptr;
			// 		}
			// 		free( subprjs );
			// 		nsubprj_strs = 0;
			// 		subprjs = nullptr;
			// 	}
			// 	old_subprj_name = "";
			// }

			ImGui::EndTable();
		}

		/* Save and cancel buttons */
		if( ImGui::Button("Save", ImVec2(0,0)) ){
            prj = new_prj(name, pn);
            // prj_add_version(prj, version, author);
            // for( size_t i = 0; i < nboms; i++){
            //     prj_version_add_bom(prj, version, sanitize_redis_string((char*)bom_versions[i].c_str()), bom_ipns[i]);
            // }
            // for( size_t i = 0; i < nsubprj; i++){
            //     prj_version_add_subprj(prj, version, sanitize_redis_string((char *)subprj_versions[i].c_str()), subprj_ipns[i], subprj_q[i]);
            // }

            /* Add to cache */ 
            if( !cache_add_prj(cache, prj) ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not add project to data storage");
            }

            /* Cleanup */
            // bom_versions.clear();
            // bom_ipns.clear();
            // subprj_versions.clear();
            // subprj_ipns.clear();
            // nsubprj = 0;

            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out project, finished writing");
            *show = false;
        }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

		if ( ImGui::Button("Cancel", ImVec2(0, 0) )){
            /* Cleanup */
            // bom_versions.clear();
            // bom_ipns.clear();
            // subprj_versions.clear();
            // subprj_ipns.clear();
            // nsubprj = 0;

            y_log_message(Y_LOG_LEVEL_DEBUG, "Cancled: Cleared out project, finished writing");
            *show = false;
        }


        ImGui::End();
    }
}

void new_prjversion_window(bool* show, DataCache** cache, Prj** prj){

    /* Buffers for text input. Can also be used for santizing inputs */
    static char version[256] = {};
    static char author[512] = {};
    static char pn[512] = {};
    static char name[1024] = {};
    static unsigned int nsubprj = 0;
    static unsigned int nboms = 0;

	static int quantity = 1;

	static std::vector<uint64_t> bom_ipns;
    static std::vector<std::string> bom_versions;
    static std::vector<unsigned int> subprj_ipns;
    static std::vector<std::string> subprj_versions;
    static std::vector<unsigned int> subprj_q;

    /* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

    const ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;

    const ImGuiTableFlags table_flags = ImGuiTableFlags_NoBordersInBody |
										ImGuiTableFlags_SortTristate;

	if( ImGui::Begin("New Project Version", show, flags ) ){

		static bool show_new_bom = false;
		static bool show_import_bom = false;

		if( !show_new_bom  && !show_import_bom){
			ImGui::SetWindowFocus("New Project Version");
		}

		if( ImGui::BeginTable("#newprjversion_table", 2, table_flags)) {
			ImGui::TableSetupColumn("##Description", ImGuiTableColumnFlags_None);
			ImGui::TableSetupColumn("##EntryField", ImGuiTableColumnFlags_None);
			imgui_LockTableLayoutWithMinColumnWidth(300);

			ImGui::TableNextRow();

			/* Text entry fields */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Author");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_author", author, sizeof( author ) - 1);
			ImGui::TableNextRow();

			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Version");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_version", version, sizeof( version) - 1, ImGuiInputTextFlags_CharsNoBlank);
			ImGui::TableNextRow();

			/* Display added BOMs */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Project BOMs");
			ImGui::TableSetColumnIndex(1);
			if( nboms == 0 ){
				ImGui::Text("No BOMs assigned to project");
			}
			else {
				for( unsigned int i = 0; i < nboms; i++ ){
					ImGui::Text("IPN: %lu | Version %s", bom_ipns[i], remove_escape_char((char*)bom_versions[i].c_str(), bom_versions[i].length()));
				}
			}
			ImGui::TableNextRow();

			uint64_t new_bom_ipn = 0;
			ImGui::TableSetColumnIndex(0);
			if (ImGui::Button("Add BOM", ImVec2(0, 0))) {
				show_new_bom = true;
			}
			ImGui::TableSetColumnIndex(1);
			if (ImGui::Button("Add BOM from File", ImVec2(0, 0))) {
				show_import_bom = true;
			}
			ImGui::TableNextRow();

			if( show_new_bom ){
				new_bom_ipn = new_bom_window_with_prj(&show_new_bom, cache, prj);
			}
			else if( show_import_bom ) {
				new_bom_ipn = import_bom_window(&show_import_bom, cache);
			}
			else {
				new_bom_ipn = 0;
			}

			if( new_bom_ipn != 0 ) {
				Bom** bom = cache_get_bom(cache, new_bom_ipn);
				char* tmp_bom_version;
				if( bom != nullptr ){
					size_t vlen = bom_get_latest_version_name(bom, &tmp_bom_version);
					if( vlen > 0 ) {
						bom_ipns.push_back(new_bom_ipn);
						bom_versions.push_back(tmp_bom_version);
						nboms++;
					}

				}
			}

			/* Display added Subprojects */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Subprojects");
			ImGui::TableSetColumnIndex(1);
			if( nsubprj == 0 ){
				ImGui::Text("No Subprojects assigned to project");
			}
			else {
				for( unsigned int i = 0; i < nsubprj; i++ ){
					ImGui::Text("IPN: %u | Version %s | Quantity: %u", subprj_ipns[i], remove_escape_char((char*)subprj_versions[i].c_str(), subprj_versions[i].length()), subprj_q[i]);
				}
			}
			ImGui::TableNextRow();

			/* Add new subproject */
			static std::string subprj_name = ""; /* Search string for bom name */
			static std::string old_subprj_name = ""; /* Used for checking if need to update */
			static std::string subprj_selection; /* Selection string for dropdown */
			static unsigned int subprj_selection_idx = 0; /* Selection index */
			static unsigned int nsubprj_strs = 0; /* Number of subprojects used */
			static char** subprjs = nullptr;	/* strings for subproject names */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Subproject Name");
			ImGui::TableSetColumnIndex(1);
			ImGui::InputText("##newprj_subprj_name_search", &subprj_name);

			/* If text is available, and different than old, then search for items */
			if( subprj_name != old_subprj_name ){
				/* Free strings if already allocated */
				if( nullptr != subprjs ){
					for( unsigned int i = 0; i < nsubprj_strs; i++ ){
						free( subprjs[i] );
						subprjs[i] = nullptr;
					}
					nsubprj_strs = 0;
					subprjs = nullptr;
				}

				nsubprj_strs = cache_search_project_name(cache, subprj_name.c_str(), &subprjs);

				/* Overwrite old name; May cause memory leaks? */
				old_subprj_name = subprj_name;
			}
			ImGui::TableNextRow();

			/* Display dropdown selection for subproject to use */
			ImGui::TableSetColumnIndex(1);
			if( ImGui::BeginCombo("##newprjver_subprj_select", subprj_selection.c_str() ) ){
				for( unsigned int i = 0; i < nsubprj_strs; i++ ){
					const bool is_selected = ( subprj_selection_idx == i );
					if( ImGui::Selectable( subprjs[i], is_selected ) ){
						subprj_selection_idx = i;
					}
					if( is_selected ){
						ImGui::SetItemDefaultFocus();
					}
				}
				ImGui::EndCombo();
			}

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Sub Project Quantity");
			ImGui::TableSetColumnIndex(1);
			if( quantity < 1) {
				quantity = 1;
			}
			ImGui::InputInt("##subprjq", &quantity);

			if( nullptr != subprjs && nsubprj_strs > 0  ){
				subprj_selection = subprjs[subprj_selection_idx];
			}
			else {
				subprj_selection = "No Results";
			}

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(1);

			/* Button to add new Subproject */
			ImGui::SameLine();
			if (nsubprj_strs > 0 && ImGui::Button("Add Subproject", ImVec2(0, 0))) {
				if( nullptr != subprjs ) {

					uint64_t subprj_ipn = cache_get_prj_ipn_from_name(cache, subprj_selection.c_str());
					y_log_message(Y_LOG_LEVEL_DEBUG, "Found ipn for subproject %s: %lu", subprj_selection.c_str(), subprj_ipn);
					Prj **subprj_tmp = cache_get_prj(cache, subprj_ipn);
					if( subprj_tmp != nullptr) {
						char* latest_version = nullptr;
						prj_get_latest_version_name(subprj_tmp, &latest_version);
						if( latest_version != nullptr) {
							y_log_message(Y_LOG_LEVEL_DEBUG, "Found latest project version for %s: %s", subprj_selection.c_str(), latest_version);
							subprj_ipns.push_back(subprj_ipn);
							subprj_versions.push_back(latest_version);
							subprj_q.push_back(quantity);
							subprj_selection = "";
							subprj_selection_idx = 0;
							quantity = 1;
							nsubprj++;
						}
					}
				}
				/* Free strings if already allocated */
				if( nsubprj_strs > 0 && nullptr != subprjs ){
					for( unsigned int i = 0; i < nsubprj_strs; i++ ){
						free( subprjs[i] );
						subprjs[i] = nullptr;
					}
					free( subprjs );
					nsubprj_strs = 0;
					subprjs = nullptr;
				}
				old_subprj_name = "";
			}
			ImGui::EndTable();
		}

		/* Save and cancel buttons */
		if( ImGui::Button("Save", ImVec2(0,0)) ){
            if( !prj_add_version(prj, version, author) ){
           		y_log_message(Y_LOG_LEVEL_ERROR, "Could not create project version: %s", version);
             	goto return_label;
            }
            for( size_t i = 0; i < nboms; i++){
                prj_version_add_bom(prj, version, sanitize_redis_string((char*)bom_versions[i].c_str()), bom_ipns[i]);
            }
            for( size_t i = 0; i < nsubprj; i++){
                prj_version_add_subprj(prj, version, sanitize_redis_string((char *)subprj_versions[i].c_str()), subprj_ipns[i], subprj_q[i]);
            }

            /* Add to cache */
            if( !cache_prj_add_version(cache, prj, version) ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not edit project to data storage");
            }
			else {
				y_log_message(Y_LOG_LEVEL_INFO, "Added version to remote");
			}
			

            /* Cleanup */
            bom_versions.clear();
            bom_ipns.clear();
            subprj_versions.clear();
            subprj_ipns.clear();
            nsubprj = 0;

            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out project, finished writing");
            *show = false;
        }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

		if ( ImGui::Button("Cancel", ImVec2(0, 0) )){
            /* Cleanup */
            bom_versions.clear();
            bom_ipns.clear();
            subprj_versions.clear();
            subprj_ipns.clear();
            nsubprj = 0;

            y_log_message(Y_LOG_LEVEL_DEBUG, "Cancled: Cleared out project, finished writing");
            *show = false;
        }

        return_label:
        	ImGui::End();
    }
}

#if 0
void edit_prj_window(bool *show, DataCache **cache){

}
#endif
