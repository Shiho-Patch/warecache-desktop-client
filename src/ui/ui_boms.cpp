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
	static unsigned int nparts = 0;

    static std::vector<std::string> line_mpns;
    static std::vector<std::string> line_ptype;
    static std::vector<unsigned int> line_q;
	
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
		ImGui::InputInt("##newbom_lineitems", (int *)&nparts);        


		/* Figure out what size the vectors should be */
		if( nparts > 0){
			line_mpns.resize(nparts);
            line_ptype.resize(nparts);
            line_q.resize(nparts);
        }

        /* Line item entries */
		std::vector<std::string>::iterator line_mpn_itr;
		std::vector<std::string>::iterator line_ptype_itr;
		std::vector<unsigned int>::iterator line_q_itr;
		line_mpn_itr = line_mpns.begin();
		line_ptype_itr = line_ptype.begin();
		line_q_itr = line_q.begin();

        std::string line_ptype_ident;
		std::string line_mpn_ident;
		std::string line_q_ident;

		for( unsigned int i = 0; i < nparts; i++ ){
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
			ImGui::InputInt(line_q_ident.c_str(), (int *)&(*line_q_itr));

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
            for (unsigned int i = 0; i < nparts; i++) {
                Part **part_vec = nullptr;
                cache_search_ptype_part_mpn(cache, line_ptype[i].c_str(), line_mpns[i].c_str(), &part_vec);

                /* Should only get first occurrance, if it exists*/
                uint64_t ipn = part_get_ipn(part_vec);

                /* IPN of 0 is not valid; means it was not found */
                if( ipn != 0 ){
                    bom_version_add_item(bom, version, line_ptype[i].c_str(), ipn, line_q[i]);
                }
            }

            if ( !cache_add_bom(cache, bom) ){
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


void edit_bom_window(bool *show, DataCache **cache){

}