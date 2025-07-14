/*
 * 	SPDX-FileCopyrightText: 2024 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "imgui.h"
#include <string>
#include <ui/ui_parts.h>
#include <utils.h>
#include <vector>

#define NEWPART_SPACING 250

void new_part_window(bool *show, DataCache **cache){

    static Part **part = nullptr;
    /* For entering in dynamic fields */
    static unsigned int ninfo = 0;
    static unsigned int nprice = 0;
    static unsigned int ndist = 0;
    static unsigned int ninv = 0;

    /* Info fields */
    static std::vector<std::string> info_key;
    static std::vector<std::string> info_val;

    /* Distributor info */
    static std::vector<std::string> dist_name;
    static std::vector<std::string> dist_pn;

    /* Inventory info */
    // static std::vector<std::string> inv_loc;
    // static std::vector<unsigned int> inv_amount;

	/* Buffers for text input. Can also be used for santizing inputs */
	static char quantity[128] = {};
	static char ptype[256] = {};
	static char mfg[512] = {};
	static char mpn[512] = {};
	static int status_sel_idx = -1;
	const char* status_options[] = {
			"Unknown",
			"Production",
			"NRND",
			"Last Time Buy",
			"Obsolete"
	};
	static const char* status_sel_string = NULL;

    /* Reset the status selection index */
	if( !(status_sel_idx >= 0 && status_sel_idx < ((uint64_t)PartStatus::MaxStatus)) ){
		status_sel_idx = 0;
	}

	/* Get the status string */
	status_sel_string = status_options[status_sel_idx];

    /* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));


    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize
                             | ImGuiWindowFlags_NoCollapse \
                             | ImGuiWindowFlags_NoSavedSettings
                             | ImGuiWindowFlags_NoCollapse;
	if( ImGui::Begin("New Part Popup", show, flags ) ){

		ImGui::SetWindowFocus("New Part Popup");

		ImGui::Text("Enter part details below");
		ImGui::Separator();

        /* Text entry fields */
		ImGui::Text("Part Type");
		ImGui::SameLine(NEWPART_SPACING);
		ImGui::InputText("##new_part_type", ptype, 255, ImGuiInputTextFlags_CharsNoBlank);
		/* Make sure that entry is lowercase */
		for( unsigned int i = 0; i < strnlen( ptype, sizeof( ptype )); i++){
			char tmp = tolower(ptype[i]);
			ptype[i] = tmp;
		}

        ImGui::Text("Part Number");
		ImGui::SameLine(NEWPART_SPACING);
		ImGui::InputText("##new_part_pn", mpn, 511, ImGuiInputTextFlags_CharsNoBlank);

		ImGui::Text("Manufacturer");
		ImGui::SameLine(NEWPART_SPACING);
		ImGui::InputText("##new_part_mfg", mfg, 511);

		ImGui::Text("Part Status");
		ImGui::SameLine(NEWPART_SPACING);
		if( ImGui::BeginCombo("##new-part-status", status_sel_string, 0 ) ){
			for( int i = 0; i < IM_ARRAYSIZE( status_options ); i++){
				const bool is_selected = ( status_sel_idx == i );
				if( ImGui::Selectable(status_options[i], is_selected ) ){
					status_sel_idx = i;
				}
				if( is_selected ){
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}

        ImGui::Text("Local Stock");
		ImGui::SameLine(NEWPART_SPACING);
		ImGui::InputText("##newpart_stock", quantity, 127, ImGuiInputTextFlags_CharsNoBlank | ImGuiInputTextFlags_CharsDecimal );

        ImGui::Spacing();

        /* Inputs for fields */
        ImGui::Text("Number of custom part fields");
        ImGui::SameLine(NEWPART_SPACING);
        ImGui::InputInt("##newpart_ninfo", (int *)&ninfo);

        ImGui::Text("Number of Distributors");
        ImGui::SameLine(NEWPART_SPACING);
        ImGui::InputInt("##newpart_ndist", (int *)&ndist);

        // ImGui::Text("Number of inventory locations");
        // ImGui::SameLine(NEWPART_SPACING);
        // ImGui::InputInt("##newpart_ninv", (int *)&ninv);

        if( ninfo > 0 ){
			if( info_key.size() != ninfo ){
				info_key.resize( ninfo );
			}
			if( info_val.size() != ninfo ){
				info_val.resize( ninfo );
			}
			ImGui::Text("Info Fields");
			ImGui::Text("Field Name"); ImGui::SameLine(NEWPART_SPACING); ImGui::Text("Value");
		}

		std::vector<std::string>::iterator info_key_itr;
		info_key_itr = info_key.begin();
		std::vector<std::string>::iterator info_val_itr;
		info_val_itr = info_val.begin();

		std::string info_key_ident;
		std::string info_val_ident;

		for( unsigned int i = 0; i < ninfo; i++ ){
			info_key_ident = "##info_key" + std::to_string(i);
			info_val_ident = "##info_val" + std::to_string(i);

			ImGui::InputText(info_key_ident.c_str(), &(*info_key_itr), ImGuiInputTextFlags_CharsNoBlank);
			ImGui::SameLine(NEWPART_SPACING);
			ImGui::InputText(info_val_ident.c_str(), &(*info_val_itr), ImGuiInputTextFlags_CharsNoBlank );

			info_key_itr++;
			info_val_itr++;
		}

        ImGui::Spacing();

		/* Distributor entries */
		if( ndist > 0 ){
			if( dist_name.size() != ndist ){
				dist_name.resize( ndist );
			}
			if( dist_pn.size() != ndist ){
				dist_pn.resize( ndist );
			}
			ImGui::Text("Distributor Information");
			ImGui::Text("Name"); ImGui::SameLine(NEWPART_SPACING); ImGui::Text("Part Number");
		}
		std::vector<std::string>::iterator dist_name_itr;
		dist_name_itr = dist_name.begin();
		std::vector<std::string>::iterator dist_pn_itr;
		dist_pn_itr = dist_pn.begin();

		std::string dist_name_ident;
		std::string dist_pn_ident;

		for( unsigned int i = 0; i < ndist; i++ ){
			dist_name_ident = "##dist_name" + std::to_string(i);
			dist_pn_ident = "##dist_pn" + std::to_string(i);

			ImGui::InputText(dist_name_ident.c_str(), &(*dist_name_itr), ImGuiInputTextFlags_CharsNoBlank );
			ImGui::SameLine(NEWPART_SPACING);
			ImGui::InputText(dist_pn_ident.c_str(), &(*dist_pn_itr), ImGuiInputTextFlags_CharsNoBlank );

			dist_name_itr++;
			dist_pn_itr++;
		}

		ImGui::Spacing();
        /* Inventory locations */
		// if( ninv > 0 ){
		// 	if( inv_loc.size() != ninv){
		// 		inv_loc.resize( ninv );
		// 	}
		// 	if( inv_amount.size() != ninv ){
		// 		inv_amount.resize( ninv );
		// 	}
		// 	ImGui::Text("Inventory Locations");
		// 	ImGui::Text("Location"); ImGui::SameLine(NEWPART_SPACING); ImGui::Text("Quantitiy");
		// }
		/* Inventory entries */
		// std::vector<std::string>::iterator inv_loc_itr;
		// inv_loc_itr = inv_loc.begin();
		// std::vector<unsigned int>::iterator inv_amount_itr;
		// inv_amount_itr = inv_amount.begin();

		// std::string inv_loc_ident;
		// std::string inv_amount_ident;

		// for( unsigned int i = 0; i < ninv; i++ ){
		// 	inv_loc_ident = "##inv_loc" + std::to_string(i);
		// 	inv_amount_ident = "##inv_amount" + std::to_string(i);

		// 	ImGui::InputText(inv_loc_ident.c_str(), &(*inv_loc_itr), ImGuiInputTextFlags_CharsNoBlank );
		// 	ImGui::SameLine(NEWPART_SPACING);
		// 	ImGui::InputInt(inv_amount_ident.c_str(), (int*)&(*inv_amount_itr));

		// 	inv_loc_itr++;
		// 	inv_amount_itr++;
		// }

        /* Save and cancel buttons */
		if( ImGui::Button("Save", ImVec2(0,0)) ){
            /* Initialize part */
            part = new_part( atoi(quantity), status_sel_idx, mpn, mfg, ptype );

            /* Add info fields */
            for( size_t i = 0; i < ninfo; i++ ){
                part_add_info(part, sanitize_redis_string((char*)info_key[i].c_str()), sanitize_redis_string((char*)info_val[i].c_str()));
            }

            /* Add Distributor information */
            for (size_t i = 0; i < ndist; i++ ){
                part_add_dist(part, sanitize_redis_string((char*)  dist_name[i].c_str()), sanitize_redis_string( (char*) dist_pn[i].c_str()));
            }

            // /* Add Inventory information */
            // for (size_t i = 0; i < ndist; i++ ){
            //     part_add_inv(part, inv);
            // }

            /* Part is ready, adding to data cache */
            if ( !cache_add_part(cache, ptype, part) ){
                y_log_message(Y_LOG_LEVEL_ERROR, "Could not add part to data storage");
            }

            //free_part(part);

            info_key.clear();
            info_val.clear();
            dist_name.clear();
            dist_pn.clear();

            memset(quantity, 0, 128);
            memset(ptype, 0, 256);
            memset(mfg, 0, 512);
            memset(mpn, 0, 512);
            y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out part, finished writing");
            *show = false;
        }
        // else {
        //     y_log_message(Y_LOG_LEVEL_ERROR, "Could not write new part to database");
        //     *show = false;
        // }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(0, 0))) {
          info_key.clear();
          info_val.clear();
          dist_name.clear();
          dist_pn.clear();

          memset(quantity, 0, 127);
          memset(ptype, 0, 255);
          memset(mfg, 0, 511);
          memset(mpn, 0, 511);
          y_log_message(Y_LOG_LEVEL_DEBUG, "Cleared out part, exiting window");
          *show = false;
        }

        ImGui::End();
    }
}
