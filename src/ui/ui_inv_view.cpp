#include <cstdio>
#include <cstdlib>
#include <imgui.h>
#include <string>
#include <vector>
#include <nfd.h>
#include <ui/ui_inv_view.h>
#include <ui/ui_inv_sensor.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

#define INVINFO_SPACING 200

static void show_container_select_window(DataCache **cache);
static void show_sensor_select_window(DataCache **cache);
static void sensor_info_window(DataCache **cache);
static void display_container(DataCache **cache, uint64_t ipn, bool *clicked);
static void display_sensor(DataCache **cache, Sensor **sensor);
static void sensor_context_window(DataCache **cache, Sensor **sensor, uint16_t x, uint16_t y, bool* show);
static void sensor_register_window(bool* show, DataCache **cache, Sensor **sensor);
static void setup_container_popup(DataCache **cache);

/* Setup container form buffers */
static char setup_sn[256]        = {'\0'};
static char setup_location[256]  = {'\0'};
static char setup_save_dir[1024] = {'\0'};
static int  setup_ctype_idx      = -1;
static const char *setup_ctype_sel = NULL;




void show_inv_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions) {
	ImGuiTabBarFlags tabbar_flags = ImGuiTabBarFlags_None;

    if( ImGui::BeginTable("view_split", 2, table_flags)) {

  		ImGui::TableSetupColumn("##Search", ImGuiTableColumnFlags_WidthFixed, 100);
		ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_WidthStretch);


		imgui_LockTableLayoutWithMinColumnWidth(300);


        ImGui::TableNextRow();

       	ImGui::TableSetColumnIndex(0);


        /* View all Containers on the left */
        ImGui::TableSetColumnIndex(0);
        if( ImGui::BeginTabBar("Inventory Selectors", tabbar_flags)) {
        	if(ImGui::BeginTabItem("\ue9b0 Containers")) {
		        if( nullptr != cache ) {
		            if ( ImGui::Button("Setup Container") ) {
		                ImGui::OpenPopup("Setup Container");
		            }
		            setup_container_popup(cache);

		            ImGui::Spacing();

		            /* Get all containers available to display */
		            if (0 != cache_get_num_container(cache)) {
		                show_container_select_window(cache);
		            }
		            else {
		                ImGui::Text("No containers have been found. Ensure the container is powered on and connected.");
		            }
		        }
         		ImGui::EndTabItem();
         	}
          	if( ImGui::BeginTabItem("Sensors")) {
           		// ImGui::Text("Implementing sensor view...");
             	if( cache_get_num_sensor(cache) > 0) {
             		show_sensor_select_window(cache);
              	}
               	else {
                	ImGui::Text("No sensors have been found in the system.");
                }
             	ImGui::EndTabItem();
           	}
 			ImGui::EndTabBar();
        }

		ImGui::TableSetColumnIndex(1);
        ImVec2 info_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
                                    dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Container Inventory", info_dimensions);
		/* Sensor display for the containers */
        if( nullptr != cache ) {
            if( __builtin_expect( cache_get_num_container( cache ) > 0, 1 ) &&  (nullptr != cache_get_selected_container( cache ) ) ){
                sensor_info_window(cache);
            }
        }
        ImGui::EndChild();
        ImGui::EndTable();
    }
}

static void setup_container_popup(DataCache **cache) {
	ImGui::SetNextWindowSize(ImVec2(500, 0), ImGuiCond_Appearing);
	if ( !ImGui::BeginPopupModal("Setup Container", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		return;
	}

	char** ctype_names = nullptr;
	size_t nctype_names = cache_get_container_type_names(cache, &ctype_names);

	if ( setup_ctype_idx < 0 || setup_ctype_idx >= (int)nctype_names ) {
		setup_ctype_idx = 0;
	}
	if ( nctype_names > 0 ) {
		setup_ctype_sel = ctype_names[setup_ctype_idx];
	}
	else {
		setup_ctype_sel = NULL;
	}

	if ( ImGui::BeginTable("##setup_form", 2, ImGuiTableFlags_None) ) {
		ImGui::TableSetupColumn("##label", ImGuiTableColumnFlags_WidthFixed, 120);
		ImGui::TableSetupColumn("##input", ImGuiTableColumnFlags_WidthStretch);

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::Text("Serial Number");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(-FLT_MIN);
		ImGui::InputText("##setup_sn", setup_sn, sizeof(setup_sn));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::Text("Location");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(-FLT_MIN);
		ImGui::InputText("##setup_location", setup_location, sizeof(setup_location));

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::Text("Container Type");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(-FLT_MIN);
		if ( ImGui::BeginCombo("##setup_ctype", setup_ctype_sel, 0) ) {
			for ( int i = 0; i < (int)nctype_names; i++ ) {
				const bool is_selected = (setup_ctype_idx == i);
				if ( ImGui::Selectable(ctype_names[i], is_selected) ) {
					setup_ctype_idx = i;
				}
				if ( is_selected ) {
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndCombo();
		}

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::Text("Save Directory");
		ImGui::TableNextColumn();
		ImGui::SetNextItemWidth(-FLT_MIN - ImGui::CalcTextSize("Browse").x - ImGui::GetStyle().ItemSpacing.x - ImGui::GetStyle().FramePadding.x * 2);
		ImGui::InputText("##setup_save_dir", setup_save_dir, sizeof(setup_save_dir));
		ImGui::SameLine();
		if ( ImGui::Button("Browse") ) {
			nfdu8char_t *folder_path = nullptr;
			nfdresult_t result = NFD_PickFolder(&folder_path, nullptr);
			if ( result == NFD_OKAY ) {
				strncpy(setup_save_dir, folder_path, sizeof(setup_save_dir) - 1);
				NFD_FreePathU8(folder_path);
			}
			else if ( result != NFD_CANCEL ) {
				y_log_message(Y_LOG_LEVEL_ERROR, "Folder dialog error: %s", NFD_GetError());
			}
		}

		ImGui::EndTable();
	}

	ImGui::Spacing();

	if ( ImGui::Button("Register") ) {
		if ( strlen(setup_sn) == 0 || strlen(setup_save_dir) == 0 || setup_ctype_sel == NULL ) {
			ImGui::OpenPopup("Setup Error");
		}
		else if ( cache_setup_container(cache, setup_sn, setup_location, setup_ctype_sel, setup_save_dir) ) {
			y_log_message(Y_LOG_LEVEL_INFO, "Container %s registered, certificates saved to %s", setup_sn, setup_save_dir);
			memset(setup_sn, '\0', sizeof(setup_sn));
			memset(setup_location, '\0', sizeof(setup_location));
			memset(setup_save_dir, '\0', sizeof(setup_save_dir));
			setup_ctype_idx = -1;
			setup_ctype_sel = NULL;
			ImGui::CloseCurrentPopup();
		}
		else {
			ImGui::OpenPopup("Setup Error");
		}
	}
	ImGui::SameLine();
	if ( ImGui::Button("Cancel") ) {
		memset(setup_sn, '\0', sizeof(setup_sn));
		memset(setup_location, '\0', sizeof(setup_location));
		memset(setup_save_dir, '\0', sizeof(setup_save_dir));
		setup_ctype_idx = -1;
		setup_ctype_sel = NULL;
		ImGui::CloseCurrentPopup();
	}

	if ( ImGui::BeginPopupModal("Setup Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
		ImGui::Text("Failed to setup container.");
		ImGui::Spacing();
		ImGui::TextWrapped("Ensure all fields are filled, the save directory exists, "
		                   "and the server is reachable.");
		ImGui::Spacing();
		if ( ImGui::Button("OK") ) {
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	if ( nctype_names > 0 ) {
		free_string_vec(ctype_names, nctype_names);
	}

	ImGui::EndPopup();
}

static void show_container_select_window(DataCache **cache){
	const float TEXT_BASE_WIDTH = ImGui::CalcTextSize("A").x;
    /* Selected item */
    Container **selected = cache_get_selected_container(cache);

    /* Flags for Table */
	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV | \
								   ImGuiTableFlags_BordersOuterH | \
								   ImGuiTableFlags_Resizable | \
								   ImGuiTableFlags_RowBg | \
                                   ImGuiTableFlags_HighlightHoveredColumn | \
                                   ImGuiTableFlags_HighlightHoveredColumn | \
								   ImGuiTableFlags_NoBordersInBody;

    /* Table for displaying all containers, selecting between them */
    ImGui::Text("Containers");
    if( ImGui::BeginTable("containers", 2, flags)) {

        /* First column will be the serial number */
        ImGui::TableSetupColumn("Serial Number", ImGuiTableColumnFlags_NoHide);
        ImGui::TableSetupColumn("Dimensions", ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
        ImGui::TableHeadersRow();

        /* Header break */
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        /* Get number of containers, serial numbers available */
        uint64_t* containers;
        size_t ncontainers = cache_get_container_ipns(cache, &containers);

        if( ncontainers > 0 && containers != nullptr) {
            bool node_clicked = false;

            /* Containers exist in the system, display them */
            for( size_t i = 0; i < ncontainers; i++) {
                bool container_selected = cache_is_selected_container(cache, containers[i]);
                display_container(cache, containers[i], &(container_selected));
                // y_log_message(Y_LOG_LEVEL_DEBUG, "Container %u , selected: %d, clicked: %d", containers[i], container_selected, node_clicked);

                if( container_selected ) {
                    // y_log_message(Y_LOG_LEVEL_DEBUG, "Container %u is open", containers[i]);
                    cache_select_container(cache, containers[i]);
                }
            }
            free_u64_vec(containers, ncontainers);
        }
        ImGui::EndTable();
    }
}

static void show_sensor_select_window(DataCache **cache) {
	const float TEXT_BASE_WIDTH = ImGui::CalcTextSize("A").x;
    /* Selected item */
    // Container **selected = cache_get_selected_sensor(cache);

    /* Flags for Table */
	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV | \
								   ImGuiTableFlags_BordersOuterH | \
								   ImGuiTableFlags_Resizable | \
								   ImGuiTableFlags_RowBg | \
								   ImGuiTableFlags_NoBordersInBody;

    /* Table for displaying all containers, selecting between them */
    ImGui::Text("Sensors");
    if( ImGui::BeginTable("sensors", 3, flags)) {
        /* First column will be the serial number */
        ImGui::TableSetupColumn("Serial Number", ImGuiTableColumnFlags_NoHide);
        ImGui::TableSetupColumn("Part Assigned", ImGuiTableColumnFlags_NoHide);
        ImGui::TableSetupColumn("Last Seen", ImGuiTableColumnFlags_NoHide);
        // ImGui::TableSetupColumn("", ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
        ImGui::TableHeadersRow();

        /* Header break */
        ImGui::TableNextRow();
        ImGui::TableNextColumn();

        /* Get number of sensors, serial numbers available */
        Sensor** sensors;
        size_t nsensors = cache_get_all_sensors(cache, &sensors);

        if( nsensors > 0 && sensors != nullptr) {
            bool node_clicked = false;

            /* Containers exist in the system, display them */
            for( size_t i = 0; i < nsensors; i++) {

	            ImGui::TableNextRow();
	            ImGui::TableNextColumn();
	            char** serial_number = sensor_get_serial(&sensors[i]);

	            ImGui::Text("%s", *serial_number);
	            free_string(serial_number);

                ImGui::TableNextColumn();

                if( sensor_check_registered(&sensors[i]) ){
                    ImGui::Text("Yes");
                }
                else {
                    ImGui::Text("No");
                }

                ImGui::TableNextColumn();
                
                time_t time_delta = time(NULL) - sensor_get_last_updated(&sensors[i]);
                std::string time_delta_string = formatTimeDuration(time_delta);
                ImGui::Text("%s", time_delta_string.c_str());
            }
            free_sensor_vec(sensors, nsensors);
        }
        ImGui::EndTable();
    }
}

static void display_container(DataCache **cache, uint64_t ipn, bool *clicked) {
    ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_Leaf |
                                  ImGuiTreeNodeFlags_NoTreePushOnOpen |
                                  ImGuiTreeNodeFlags_SpanFullWidth;

    bool is_selected = cache_is_selected_container(cache, ipn);

    if( *clicked || is_selected ){
        node_flags |= ImGuiTreeNodeFlags_Selected;
    }

    ImGui::TableNextRow();
    ImGui::TableNextColumn();
    char* serial_number;
    Container **container = cache_get_container(cache, ipn);
    container_get_serial(container, &serial_number);

    bool open = ImGui::TreeNodeEx(serial_number, node_flags);

    if (ImGui::IsItemClicked() ) {
        y_log_message(Y_LOG_LEVEL_DEBUG, "Container %u clicked", ipn);
        cache_select_container(cache, ipn);
    }

    ImGui::TableNextColumn();

    /* Get dimensions of selected container */
    uint16_t xdim = container_get_dimension_x(container);
    uint16_t ydim = container_get_dimension_y(container);

    ImGui::Text("%dx%d", xdim, ydim);
    free_container(container);
}

static void sensor_info_window(DataCache **cache){
    Container **container = cache_get_selected_container(cache);
    static char last_container_sn[256] = {'\0'};
    static bool **show_context_menu = nullptr;
    if( nullptr != container ) {

        /* Get dimensions of selected container */
        uint16_t xdim = container_get_dimension_x(container);
        uint16_t ydim = container_get_dimension_y(container);
        uint64_t ipn = container_get_ipn(container);
        char *sn = nullptr;
        size_t sn_len = container_get_serial(container, &sn);
        ImGui::Text("%s", sn);
        ImGui::Separator();

        if( strncmp(sn, last_container_sn, 256) ){
            memset(last_container_sn, '\0', 256);
            strncpy(last_container_sn, sn, 255);
            printf("Resetting show_context_menu\n");
            free(show_context_menu);

            /* Single allocation: row pointers followed by contiguous bool data */
            show_context_menu = (bool **)calloc(1, ydim * sizeof(bool*) + (size_t)ydim * xdim * sizeof(bool));
            if( show_context_menu != nullptr ){
                bool *data = (bool*)(show_context_menu + ydim);
                for( uint16_t i = 0; i < ydim; i++ ){
                    show_context_menu[i] = data + i * xdim;
                }
            }
        }


        char sensor_location_name[64];
        /* Table representation of bins*/
        // ImGui::BeginChild("SensorBoxes");
        if (ImGui::BeginTable("container_sensors", ydim,
                              (ImGuiTableFlags_ScrollX |
                               ImGuiTableFlags_ScrollY |
                               ImGuiTableFlags_SortTristate |
                               ImGuiTableFlags_NoClip |
                               ImGuiTableFlags_PadOuterX))) {
            /* Rows */
        	for (uint16_t x = 0; x < xdim; x++) {

            	ImGui::TableNextRow();
             /* Columns */
				for (uint16_t y = 0; y < ydim; y++) {
				    ImGui::TableSetColumnIndex(y);
				    snprintf(sensor_location_name, 64, "%s#%d#%d", "spos", x, y);
				    // ImGui::BeginChild(sensor_location_name, ImVec2(250, 150), true);
				    // ImGui::Text("Position: %d,%d", x, y);
				    Sensor **sensor = cache_container_get_sensor(cache, ipn, x, y);
				    // display_sensor(cache, sensor);
				    drawSensorWidget(sensor_location_name, cache, sensor, ImVec2(250, 150));
				    // ImGui::EndChild();

				    if( show_context_menu != nullptr ){
				        sensor_context_window(cache, sensor, x, y, &(show_context_menu[y][x]) );
				    }

				    free_sensor(sensor);
				}
          	}
           	ImGui::EndTable();
        }
        // ImGui::EndChild();
    }
}

static void display_sensor(DataCache** cache, Sensor **sensor){
    if (nullptr != sensor) {
        y_log_message(Y_LOG_LEVEL_DEBUG, "Sensor found");
        char **sn_ptr = sensor_get_serial(sensor);
        static char sn[33];
        snprintf(sn, 33, "%s\0", *sn_ptr);

        uint64_t q = sensor_get_quantity(sensor);
        time_t last_updated = sensor_get_last_updated(sensor);
        Part **part = cache_sensor_get_part(cache, sn_ptr);

        /* Sensor has been registered */
        if( nullptr != part){
            char **ptype = part_get_ptype(part);
            char **mpn = part_get_mpn(part);
            char **mfg = part_get_mfg(part);
            if( last_updated == 0) {
                ImGui::Text("Last updated: Never");
            }
            else {
                ImGui::Text("Last updated: %s", asctime(localtime(&last_updated)));
            }

            ImGui::Text("%s", *ptype);
            ImGui::Text("%s", *mpn);
            ImGui::Text("%s", *mfg);
            ImGui::Text("%u", q);

            // printf("Found part for sensor: %s\n", sn);

            free_string(ptype);
            free_string(mpn);
            free_string(mfg);
            free_part(part);
        }
        /* Sensor has not been registered */
        else {
            // printf("Sensor %s has no part\n", sn);

            // y_log_message(Y_LOG_LEVEL_DEBUG, "Sensor has not been registered");
            ImGui::Text("%s", sn);
            ImGui::Text("No Part Found");
        }
    }
    else {
        ImGui::Text("No Sensor Installed");
    }
}

static void sensor_context_window(DataCache **cache, Sensor **sensor, uint16_t x, uint16_t y, bool* show){
    // ImGuiPopupFlags flags = ImGuiPopupFlags_NoOpenOverExistingPopup
    //                       | ImGuiPopupFlags_MouseButtonRight
    //                       | ImGuiPopupFlags_NoReopen;

    static bool sensor_register_show = false;

    if (nullptr != sensor) {
        char **sn_ptr = sensor_get_serial(sensor);
        static char sn[33];
        snprintf(sn, 33, "%s\0", *sn_ptr);

        char context_id[64] = {0};

        snprintf(context_id, 63, "context_window_%d_%d", x, y);

        if (ImGui::BeginPopupContextItem(context_id) ){

            if( ImGui::Button("Assign Part") ) {
                // printf("Assigning part to sensor: %s\n", sn);
                // sensor_register_show = true;
                *show = true;
                ImGui::CloseCurrentPopup();
            }
            if( ImGui::Button("Unassign Part") ) {
                ImGui::CloseCurrentPopup();

                if (cache_sensor_unregister_part(cache, sn) ) {
                    y_log_message(Y_LOG_LEVEL_INFO, "Unregistered part from sensor");
                }
                else {
                    y_log_message(Y_LOG_LEVEL_ERROR, "Could not unregister part from sensor");
                }
            }
            if( ImGui::Button("Reset Sensor") ) {
                ImGui::CloseCurrentPopup();

                if (cache_sensor_reset(cache, sn) ) {
                    y_log_message(Y_LOG_LEVEL_INFO, "Reset sensor");
                }
                else {
                    y_log_message(Y_LOG_LEVEL_ERROR, "Could not reset sensor");
                }
            }

            ImGui::EndPopup();
        }
        if( *show ) {
            sensor_register_window(show, cache, sensor);
        }

    }
}

static void sensor_register_window(bool* show, DataCache **cache, Sensor **sensor){


    ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize
                             | ImGuiWindowFlags_NoCollapse \
                             | ImGuiWindowFlags_NoSavedSettings;


    static uint64_t q = 0;

    char **sn_ptr = sensor_get_serial(sensor);
    static char sn[33];
    snprintf(sn, 33, "%s\0", *sn_ptr);

    static uint64_t ipn = 0;

    char**  ptypes;
    static int ptype_sel_idx = -1;
    static const char *ptype_sel_string = NULL;
    size_t nptypes = cache_get_part_type_names(cache, &ptypes);

    char**  mpns;
    static int mpn_sel_idx = -1;
    static const char *mpn_sel_string = NULL;
    static size_t nmpns = 0;


    /* Reset the selection index */
    if( !(ptype_sel_idx >= 0 && ptype_sel_idx < (int)nptypes ) ){
        ptype_sel_idx = 0;
    }



    if( nptypes > 0 ){
        ptype_sel_string = ptypes[ptype_sel_idx];
    }
    else {
        ptype_sel_string = nullptr;
    }

    if ( ptype_sel_string != nullptr) {
        nmpns = cache_get_part_mpns(cache, ptype_sel_string, & mpns);

        if (!(mpn_sel_idx >= 0 && mpn_sel_idx < (int)nmpns)) {
            mpn_sel_idx = 0;
        }

        if( nmpns > 0 ){
            mpn_sel_string   = mpns[mpn_sel_idx];
        }
        else {
            mpn_sel_string   = nullptr;
        }

    }
    else {
        nmpns = 0;
        mpn_sel_string   = nullptr;

    }

    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::Begin("RegisterSensorPart", show, flags) ){
        // printf("Assigning part to sensor: %s\n", sn);

        ImGui::Text("Register Part");
        ImGui::Separator();

        ImGui::Text("Part Type");
        ImGui::SameLine(INVINFO_SPACING);
        if( ImGui::BeginCombo("##register-sensor-ptype", ptype_sel_string, 0 ) ){
            for( int i = 0; i < (int)nptypes; i++){
                const bool is_selected = ( ptype_sel_idx == i );
                if( ImGui::Selectable(ptypes[i], is_selected ) ){
                    ptype_sel_idx = i;
                }
                if( is_selected ){
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::Text("Part Number");
        ImGui::SameLine(INVINFO_SPACING);
        if( ImGui::BeginCombo("##register-sensor-mpn", mpn_sel_string, 0 ) ){
            for( int i = 0; i < (int)nmpns; i++){
                const bool is_selected = ( mpn_sel_idx == i );
                if( ImGui::Selectable(mpns[i], is_selected ) ){
                    mpn_sel_idx = i;
                }
                if( is_selected ){
                    ImGui::SetItemDefaultFocus();
                }
            }
            ImGui::EndCombo();
        }

        ImGui::Text("Quantity");
        ImGui::SameLine(INVINFO_SPACING);
        ImGui::InputInt("##register-sensor-q", (int *)&q);

        if( ImGui::Button("Apply") ) {
            Part **part = cache_get_part_from_mpn(cache, ptype_sel_string, mpn_sel_string);
            if (ptype_sel_string != nullptr && mpn_sel_string != nullptr && part != nullptr ){
                uint64_t ipn = part_get_ipn(part);
                if( cache_sensor_register_part(cache, sn, ptype_sel_string, ipn, q) ){
                    y_log_message(Y_LOG_LEVEL_INFO, "Registered part to sensor");
                }
                else {
                    y_log_message(Y_LOG_LEVEL_ERROR, "Could not register part from sensor");
                }
            }
            *show = false;
        }

        ImGui::SetItemDefaultFocus();
        ImGui::SameLine();

        if( ImGui::Button("Cancel") ){
            *show = false;
        }
        ImGui::End();
    }

    /* Reset state when window closes (Apply, Cancel, or X button) */
    if( !(*show) ){
        mpn_sel_idx = -1;
        ptype_sel_idx = -1;
        ptype_sel_string = nullptr;
        mpn_sel_string = nullptr;
    }
}
