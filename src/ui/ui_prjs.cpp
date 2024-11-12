/*
 * 	SPDX-FileCopyrightText: 2024 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#include <string>
#include <ui/ui_prjs.h>
#include <vector>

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

    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;

	if( ImGui::Begin("New Project Window", show, flags ) ){
		ImGui::Text("Enter project details below");
		ImGui::Separator();
        
        /* Text entry fields */
		ImGui::Text("Project Name");
		ImGui::SameLine();
		ImGui::InputText("##newprj_name", name, (sizeof(name) - 1));

		ImGui::Text("Part Number");
		ImGui::SameLine();
		ImGui::InputText("##newprj_pn", pn, sizeof(pn) - 1);

		ImGui::Text("Author");
		ImGui::SameLine();
		ImGui::InputText("##newprj_author", author, sizeof( author ) - 1);

		ImGui::Text("Version");
		ImGui::SameLine();
		ImGui::InputText("##newprj_version", version, sizeof( version) - 1, ImGuiInputTextFlags_CharsNoBlank);


		/* Display added BOMs */
		ImGui::Text("Project BOMs");
		if( nboms == 0 ){
			ImGui::Text("No BOMs assigned to project");
		}
		else {
			for( unsigned int i = 0; i < nboms; i++ ){
				ImGui::Text("IPN: %u | Version %s", bom_ipns[i], bom_versions[i].c_str());
			}
		}

		/* Display added Subprojects */
		ImGui::Text("Subprojects");
		if( nsubprj == 0 ){
			ImGui::Text("No Subprojects assigned to project");
		}
		else {
			for( unsigned int i = 0; i < nsubprj; i++ ){
				ImGui::Text("IPN: %u | Version %s | Quantity: %u", subprj_ipns[i], subprj_versions[i].c_str(), subprj_q[i]);
			}
		}


        /* Save and cancel buttons */
		if( ImGui::Button("Save", ImVec2(0,0)) ){
            prj = new_prj(name, pn);
            prj_add_version(prj, version, author);
            for( size_t i = 0; i < nboms; i++){
                prj_version_add_bom(prj, version, bom_versions[i].c_str(), bom_ipns[i]);
            }
            for( size_t i = 0; i < nsubprj; i++){
                prj_version_add_subprj(prj, version, subprj_versions[i].c_str(), subprj_ipns[i], subprj_q[i]);
            }

            /* Add to cache */
            if( !cache_add_prj(cache, prj) ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not add project to data storage");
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


        ImGui::End();
    }
}
