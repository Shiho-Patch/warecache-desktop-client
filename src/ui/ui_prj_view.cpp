#include <cstdio>
#include <cstdlib>
#include <imgui.h>
#include <imchart.h>
#include <math.h>
#include <misc/cpp/imgui_stdlib.h>
#include <time.h>
#include <ui/ui_prj_view.h>
#include <ui/ui_prjs.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

#define PRJINFO_SPACING 200

static const char *part_status_str[(uint64_t)Lifecycle::MaxStatus] = {
	"Unknown",
	"Production",
	"NRND",
	"Last Time Buy",
	"Obsolete"
};

static const char* prod_status_label(int32_t s) {
	switch(s) {
		case 0: return "Draft";
		case 1: return "Pending";
		case 2: return "Confirmed";
		case 3: return "In Progress";
		case 4: return "Completed";
		case 5: return "Cancelled";
		default: return "Unknown";
	}
}

static void show_prj_select_window(DataCache **cache);
static void prj_data_window(DataCache **cache);
static void prj_info_tab( DataCache** cache );
static void prj_bom_tab( DataCache **cache );
static void prj_production_tab( DataCache **cache );
static void display_prj(DataCache **cache, bool show_all);
static void display_prj_node(DataCache **cache, uint64_t ipn, const char* pinned_version = nullptr);
static void display_prj_node_flat(DataCache **cache, uint64_t ipn);
static void display_unit_cost_plot(DataCache **cache, Prj **prj, char *version);

static bool prj_version_selection(Prj** prj, size_t* idx, char** selected_version) {
	char** prj_versions;
	char* prj_latest_version;
	size_t nprj_versions = prj_get_version_names(prj, &prj_versions);
	size_t prj_latest_version_len = prj_get_latest_version_name(prj, &prj_latest_version);

	if( nprj_versions != 0 && prj_versions != nullptr) {
		/* Reset to latest if nothing has been selected yet */
		if( !((*idx >= 0) && (*idx < nprj_versions)) ) {
			*idx = nprj_versions - 1;
			*selected_version = (char*)calloc(prj_latest_version_len + 1, sizeof(char));
			strncpy(*selected_version, prj_latest_version, prj_latest_version_len);
		}
		else {
			*selected_version = (char*)calloc(513, sizeof(char));
			strncpy(*selected_version, prj_versions[*idx], 512);
		}

		ImGui::Text("Project Version");
		ImGui::SameLine(PRJINFO_SPACING);
		if( ImGui::BeginCombo("##select-prj-ver", *selected_version, 0) ) {
		for( size_t i = 0; i < nprj_versions; i++ ) {
			const bool is_selected = (*idx == i );
			if( ImGui::Selectable(prj_versions[i], is_selected ) ) {
				*idx = i;
			}
			if( is_selected ){
				ImGui::SetItemDefaultFocus();
			}
		}
			ImGui::EndCombo();
		}

		free_string_vec(prj_versions, nprj_versions);
		free_string(&prj_latest_version);
		return true;
	}
	else {
		return false;
	}
}


void show_prj_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions) {

	if( ImGui::BeginTable("view_split", 2, table_flags) ){

		ImGui::TableSetupColumn("##Search", ImGuiTableColumnFlags_WidthFixed, 200);
		ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_WidthStretch);

		imgui_LockTableLayoutWithMinColumnWidth(500);

		ImGui::TableNextRow();

		/* Project view on the left */
		ImGui::TableSetColumnIndex(0);
		/* Show project view */
		ImVec2 search_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
		             					  dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Project Selector", search_dimensions);
		if( nullptr != cache ){
			if( cache_prj_len( cache ) != 0 ){
				show_prj_select_window(cache);
			}
			else {
				/* No projects exist, display that to make it obvious */
				ImGui::Text("No projects exist in the database.");
				ImGui::Text("Please create a new project.");
			}
		}
		ImGui::EndChild();


		/* Info view on the right */
		ImGui::TableSetColumnIndex(1);
		ImVec2 info_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
		             					  dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Project Information", info_dimensions);

		/* Get selected project */
		if( nullptr != cache ){
			Prj **prj = cache_get_selected_prj(cache);
			if (__builtin_expect(cache_prj_len(cache) > 0, 1) && (nullptr != prj)) {
				prj_data_window( cache );
			}
			if( prj != nullptr) {
				free_prj(prj);
			}
		}

		ImGui::EndChild();
		ImGui::EndTable();
	}
}

static void show_prj_select_window(DataCache **cache){
	const float TEXT_BASE_WIDTH = ImGui::CalcTextSize("A").x;

	/* Flags for Table */
	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV |
								   ImGuiTableFlags_BordersOuterH |
								   ImGuiTableFlags_Resizable |
								   ImGuiTableFlags_RowBg |
								   ImGuiTableFlags_HighlightHoveredColumn |
								   ImGuiTableFlags_NoBordersInBody;

	ImGui::Text("Projects");

	static bool show_all = false;

	ImGui::Checkbox("All Projects", &show_all);


	/* Set colums, items in table */
	if( ImGui::BeginTable("projects", 3, flags)){
		/* First column will use default _WidthStretch when ScrollX is
		 * off and _WidthFixed when ScrollX is on */
		ImGui::TableSetupColumn("Name",   	ImGuiTableColumnFlags_NoHide);
		ImGui::TableSetupColumn("Date",   	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
		ImGui::TableSetupColumn("Latest Version",	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
		// ImGui::TableSetupColumn("Author", 	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 18.0f);
		ImGui::TableHeadersRow();


		if( nullptr != cache ){
			display_prj(cache, show_all);
		}
		ImGui::EndTable();
	}

}

static void prj_data_window(DataCache **cache){
	/* Show BOM/Information View */
	Prj **selected = cache_get_selected_prj(cache);
	ImGuiTabBarFlags tabbar_flags = ImGuiTabBarFlags_None;
	if( selected != nullptr && ImGui::BeginTabBar("Project Info", tabbar_flags ) ){
		if( ImGui::BeginTabItem("Info") ){
			prj_info_tab( cache );
			ImGui::EndTabItem();
		}
		if( ImGui::BeginTabItem("BOM") ){
			prj_bom_tab( cache );
			ImGui::EndTabItem();
		}
		if( ImGui::BeginTabItem("Production") ){
			prj_production_tab( cache );
			ImGui::EndTabItem();
		}
		ImGui::EndTabBar();
	}

	free_prj(selected);
}

static void display_prj(DataCache **cache, bool show_all){
	size_t nprjs = 0;
	uint64_t* ipns;
	if( !show_all ) {
		if ( (nprjs = cache_get_all_toplevel_prj_ipns(cache, &ipns)) ){
			for( size_t i = 0; i < nprjs; i++ ){
				display_prj_node(cache, ipns[i]);
			}
			free_u64_vec(ipns, nprjs);
		}
	}
	else {
		if ( (nprjs = cache_get_prj_ipns(cache, &ipns)) ){
			for( size_t i = 0; i < nprjs; i++ ){
				display_prj_node_flat(cache, ipns[i]);
			}
			free_u64_vec(ipns, nprjs);
		}
	}
}

static void prj_info_tab(DataCache **cache){

	/* Get selected project */
	Prj **prj = cache_get_selected_prj(cache);
	char *pn;
	char *prj_name;
	prj_get_name(prj, &prj_name);
	prj_get_pn(prj, &pn);
	// char** prj_versions;
	// char* prj_latest_version;
	static size_t idx = (size_t)-1;
	static char *version = nullptr;
	// size_t nprj_versions = prj_get_version_names(prj, &prj_versions);
	// size_t prj_latest_version_len = prj_get_latest_version_name(prj, &prj_latest_version);

	/* Project version selection dropdown */
	if (!prj_version_selection(prj, &idx, &version)) {
		ImGui::Text("No versions available for this project");
	}

	static int last_nunits = 0;
	static int nunits = 1;
	static double normal_cost = 0.0;
	static double optimal_cost = 0.0;

	static PartQuantity* missing_parts = nullptr;
	static int64_t nmissing_parts = 0;

	static double parts_count_lifecycle[(uint64_t)Lifecycle::MaxStatus] = {0};

	/* Show information about project with selections for versions etc */
	ImGui::Text("Project Information Tab");
	ImGui::Separator();

	ImGui::Text("Project Part Number: %s", pn);

	/* Project Version */
	if( version != nullptr){
		ImGui::Text("Project Version: %s", version);
	}
	else {
		ImGui::Text("No version found for this project.");
	}

	ImGui::Separator();
	static bool show_newprj_window = false;
	if (ImGui::Button("New Version") ) {
		show_newprj_window = true;
	}
	if( show_newprj_window ) {
		new_prjversion_window(&show_newprj_window, cache, prj);
	}

	/* Information display */

	if( version != nullptr){

		/* Number of units for calculation */
		ImGui::Text("Number of units");
		ImGui::SameLine();
		ImGui::InputInt("##project_units", (int *)&nunits);
		if( nunits < 1 ){
			nunits = 1;
		}

		/* Analytics calculation */
		if( nunits != last_nunits ){
			/* Free old vector */
			free_vec_partquantity(&missing_parts, nmissing_parts);
			y_log_message(Y_LOG_LEVEL_DEBUG, "Updating cost");
			optimal_cost = cache_prj_get_optimal_unit_cost(cache, prj, version, nunits);
			normal_cost = cache_prj_get_unit_cost(cache, prj, version, nunits);

			nmissing_parts = get_prj_insufficient_stock(cache, prj, version, nunits, &missing_parts);
			last_nunits = nunits;

		}

		/* Calculate number of parts for each lifecycle status */
		for( uint64_t i = 0; i < (uint64_t)Lifecycle::MaxStatus; i++) {
			int64_t tmp = cache_get_prj_part_for_lifecycle(cache, prj, version, nullptr, (Lifecycle)i);
			// printf("Part lifecycle[%u] = %ld\n", i, tmp);
			parts_count_lifecycle[i] = (double)tmp;
		}

		/* Plots */
		if( ImGui::BeginTable("#PrjAnalyticsPlots", 2)) {

			ImGuiTableColumnFlags column_flags = ImGuiTableColumnFlags_NoHide
											   | ImGuiTableColumnFlags_NoClip
											   | ImGuiTableColumnFlags_NoSort
											   | ImGuiTableColumnFlags_NoResize
											   | ImGuiTableColumnFlags_NoReorder;


			ImGui::TableSetupColumn("Part Status", column_flags);
			ImGui::TableSetupColumn("Unit Cost", column_flags);
			ImGui::TableHeadersRow();
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			/* Part lifecycle Display */
			float pie_width = ImGui::GetContentRegionAvail().x;
			if (ImChart::BeginChart("##part_status_pichart", ImVec2(pie_width, 300), ImChartFlags_NoAxes | ImChartFlags_NoGrid)) {
				ImChart::SetupLegend(ImChartLocation_West, ImChartLegendFlags_Outside);
				ImChart::PlotPie(part_status_str, parts_count_lifecycle, (int)Lifecycle::MaxStatus, 0.5, 0.5, 0.4, ImChartPieFlags_NoLabels);
				ImChart::EndChart();
			}

			ImGui::TableNextColumn();

			display_unit_cost_plot(cache, prj, version);

			ImGui::EndTable();

		}

		/* Cost display */
		if( normal_cost > 0 ){
			ImGui::Text("Cost per unit: $%.4lf", normal_cost);
			ImGui::Text("Optimal Cost per unit: $%.4lf", optimal_cost);
			// display_unit_cost_plot(cache, prj, version);
		}
		else {
			ImGui::Text("Could not calculate cost");
		}



		if( nmissing_parts > 0 && missing_parts != nullptr ) {
			static const ImGuiTableFlags table_flags =  ImGuiTableFlags_SizingStretchProp | \
														ImGuiTableFlags_Resizable | \
														ImGuiTableFlags_NoSavedSettings | \
														ImGuiTableFlags_BordersOuter | \
														ImGuiTableFlags_Sortable | \
														ImGuiTableFlags_SortMulti | \
														ImGuiTableFlags_ScrollY | \
														ImGuiTableFlags_BordersV | \
														ImGuiTableFlags_Reorderable | \
														ImGuiTableFlags_HighlightHoveredColumn | \
														ImGuiTableFlags_ContextMenuInBody;
			ImGui::Text("Requires order of the following parts for the quantities requested");
			if( ImGui::BeginTable("MissingParts", 5, table_flags) ){
				ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_DefaultSort);
				ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("MPN", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Quantitiy", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableHeadersRow();

				for (size_t i = 0; i < nmissing_parts; i++) {
					Part** part = missing_parts[i].part;
					uint64_t q  = missing_parts[i].quantity;

					char** ptype_ptr = part_get_ptype(part);
					char** mfg_ptr   = part_get_mfg(part);
					char** mpn_ptr   = part_get_mpn(part);

					char* ptype = *ptype_ptr;
					char* mfg   = *mfg_ptr;
					char* mpn   = *mpn_ptr;

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%d", i);

					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%s", ptype);

					ImGui::TableSetColumnIndex(2);
					ImGui::Text("%s", mfg);

					ImGui::TableSetColumnIndex(3);
					ImGui::Text("%s", mpn);

					ImGui::TableSetColumnIndex(4);
					ImGui::Text("%u", q);

					free_string(ptype_ptr);
					free_string(mfg_ptr);
					free_string(mpn_ptr);
				}
				ImGui::EndTable();
			}
		}
		else if (nmissing_parts < 0) {
			y_log_message(Y_LOG_LEVEL_ERROR, "Issue %d with getting missing parts for project: %s:%s", nmissing_parts, prj_name, version );
			ImGui::Text("Missing parts error: %d", nmissing_parts);
		}
		else {
			ImGui::Text("All parts are available!");
		}

		free_string(&pn);
		free_string(&prj_name);
		free_string(&version);
		version = nullptr;
		free_prj(prj);
		prj = nullptr;
	}

}

static void display_bom_line(DataCache** cache, Item** item){
// 			ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_DefaultSort);
// 			ImGui::TableSetupColumn("MPN", ImGuiTableColumnFlags_PreferSortAscending);
// 			ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
// 			ImGui::TableSetupColumn("Quantitiy", ImGuiTableColumnFlags_PreferSortAscending);
// 			ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_PreferSortAscending);


	uint64_t item_q = bom_item_get_q(item);

	Part** part = nullptr;

	if( item != nullptr){
		part = cache_bom_line_to_part(cache, item);
	}


	if( part != nullptr ){

		char** mfg_ptr = part_get_mfg( part );
		char** mpn_ptr = part_get_mpn( part );
		char** ptype_ptr = part_get_ptype( part );


		char* mfg = *mfg_ptr;
		char* mpn = *mpn_ptr;
		char* ptype = *ptype_ptr;


		ImGui::TableSetColumnIndex(1);
		ImGui::Text(mpn);

		ImGui::TableSetColumnIndex(2);
		ImGui::Text(mfg);

		ImGui::TableSetColumnIndex(3);
		ImGui::Text("%d",item_q);

		ImGui::TableSetColumnIndex(4);
		ImGui::Text(ptype);

		free_string(mfg_ptr);
		free_string(mpn_ptr);
		// free(mpn);
		free_string(ptype_ptr);
		free_part(part);
	}
}


static void prj_bom_tab( DataCache **cache ){

	static const ImGuiTableFlags table_flags =  ImGuiTableFlags_SizingStretchProp | \
												ImGuiTableFlags_Resizable | \
												ImGuiTableFlags_NoSavedSettings | \
												ImGuiTableFlags_BordersOuter | \
												ImGuiTableFlags_ScrollY | \
												ImGuiTableFlags_BordersV | \
												ImGuiTableFlags_Reorderable | \
												ImGuiTableFlags_HighlightHoveredColumn | \
												ImGuiTableFlags_ContextMenuInBody;
												// ImGuiTableFlags_Sortable | \
												// ImGuiTableFlags_SortMulti | \


	Prj **prj = cache_get_selected_prj(cache);

	/* Version select indexes */
	static size_t prj_ver_sel_idx = -1;
	static size_t bom_sel_idx = -1;

	/* Selection strings */
	static char *prj_ver_sel_string = NULL;
	static char *bom_sel_string = NULL;



	/* Get prj version names, and latest */
	char** prj_versions;
	char* prj_latest_version;
	size_t nprj_versions = prj_get_version_names(prj, &prj_versions);
	size_t prj_latest_version_len = prj_get_latest_version_name(prj, &prj_latest_version);

	uint64_t prj_ipn = prj_get_ipn(prj);

	/* BOM versions; need to be careful, since will only be available once project version has been selected */
	char** prj_boms = NULL;
	char* prj_bom_latest_version = NULL;
	size_t nprj_boms = 0;

	if( (nprj_versions >0) && (prj_versions != nullptr) ){

		/* Reset to latest if nothing has been selected yet */
		if( !(prj_ver_sel_idx >= 0 && prj_ver_sel_idx < nprj_versions) ) {
			prj_ver_sel_idx = nprj_versions - 1;
			prj_ver_sel_string = prj_latest_version;

		}

		prj_ver_sel_string = prj_versions[prj_ver_sel_idx];

		/* Get prj_boms for selection */
		nprj_boms = cache_get_bom_names_for_prj_version(cache, prj_ipn, prj_ver_sel_string, &prj_boms);
		// printf("Project version: %s, nboms: %d\n", prj_ver_sel_string, nprj_boms);
		bom_sel_idx = 0;
		if( nprj_boms > 0 ){//&& prj_boms != nullptr ) {
			bom_sel_string = prj_boms[bom_sel_idx];
		}
		else {
			bom_sel_string = "No BOMs Found";
		}

		if( !(bom_sel_idx >= 0 && bom_sel_idx < nprj_boms) ) {
			bom_sel_idx = 0;
		}

		/* Dropdown for selecting BOM, and version */
		if( prj_versions != nullptr ){
			ImGui::Text("Project Version");
			ImGui::SameLine(PRJINFO_SPACING);
			if( ImGui::BeginCombo("##select-prj-ver", prj_ver_sel_string, 0) ) {
				for( size_t i = 0; i < nprj_versions; i++ ) {
					const bool is_selected = (prj_ver_sel_idx == i );
					if( ImGui::Selectable(prj_versions[i], is_selected ) ) {
						prj_ver_sel_idx = i;
					}
					if( is_selected ){
						ImGui::SetItemDefaultFocus();
					}
				}
				ImGui::EndCombo();
			}

			ImGui::Text("BOM");
			ImGui::SameLine(PRJINFO_SPACING);
			if( prj_boms != nullptr && bom_sel_string != nullptr ) {
				if( ImGui::BeginCombo("##select-prj-bom", bom_sel_string, 0) ) {
					for( size_t i = 0; i < nprj_boms; i++ ) {
						const bool is_selected = (bom_sel_idx == i );
						if( ImGui::Selectable(prj_boms[i], is_selected ) ) {
							bom_sel_idx = i;
						}
						if( is_selected ){
							ImGui::SetItemDefaultFocus();
						}
					}
					ImGui::EndCombo();
				}
			}

		}

		if( prj != nullptr) {
			if( ImGui::BeginTable("BOM", 5, table_flags)) {
				ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_DefaultSort);
				ImGui::TableSetupColumn("MPN", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Quantitiy", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableHeadersRow();

				/* Get bom that was selected */
				if( bom_sel_string != nullptr && prj_ver_sel_string != nullptr ){
					Bom** selected_bom = cache_get_bom_from_prj_version(cache, prj_ipn, prj_ver_sel_string, bom_sel_string);
					// uint64_t bom_ipn = bom_get_ipn(selected_bom);
					char* bom_version = nullptr;
					bom_get_latest_version_name(selected_bom, &bom_version);
					// Part** parts = nullptr;
					if( selected_bom != nullptr ) {
						/* TODO: Implement sorting here, need to work on that */

						/* Display bom lines */

						/* Get all bom lines*/
						size_t nparts = bom_version_item_len(selected_bom, bom_version);
						for( size_t i = 0; i < nparts; i++) {
							ImGui::TableNextRow();
							ImGui::TableSetColumnIndex(0);
							ImGui::Text("%ld", i);
							Item** line_item = bom_version_get_item(selected_bom, bom_version, i);
							display_bom_line(cache, line_item);
							free_item(line_item);
						}
						free_bom(selected_bom);
					}
					free_string(&bom_version);
				}

				ImGui::EndTable();
			}
			free_string_vec(prj_versions, nprj_versions);
			free_string(&prj_latest_version);
			free_prj(prj);
		}
		else {
			ImGui::Text("No BOM Selected");
		}

	}

	else {
		ImGui::Text("No versions available for this project");
	}
}

static void prj_production_tab( DataCache **cache ){

	static const ImGuiTableFlags table_flags =  ImGuiTableFlags_SizingStretchProp | \
												ImGuiTableFlags_Resizable | \
												ImGuiTableFlags_NoSavedSettings | \
												ImGuiTableFlags_BordersOuter | \
												ImGuiTableFlags_ScrollY | \
												ImGuiTableFlags_BordersV | \
												ImGuiTableFlags_Reorderable | \
												ImGuiTableFlags_HighlightHoveredColumn | \
												ImGuiTableFlags_ContextMenuInBody;

	Prj **prj = cache_get_selected_prj(cache);
	if( prj == nullptr ){
		ImGui::Text("No project selected");
		return;
	}

	/* Version selection */
	static size_t prod_ver_idx = (size_t)-1;
	static char *prod_version = nullptr;

	if( !prj_version_selection(prj, &prod_ver_idx, &prod_version) ){
		ImGui::Text("No versions available for this project");
		free_prj(prj);
		return;
	}

	/* Get project MPN for the query */
	char *prj_pn = nullptr;
	prj_get_pn(prj, &prj_pn);

	ImGui::Separator();

	/* Fetch produced units for this project + version */
	ProducedProject ***produced = nullptr;
	size_t nproduced = cache_get_produced_for_project(cache, prj_pn, prod_version, &produced);

	/* Count reserved (pending) vs completed */
	int reserved_count = 0;
	int completed_count = 0;
	for( size_t i = 0; i < nproduced; i++ ){
		if( produced_project_get_time_completed(produced[i]) == 0 ){
			reserved_count++;
		}
		else {
			completed_count++;
		}
	}

	ImGui::Text("Total: %zu  |  Reserved: %d  |  Completed: %d",
				nproduced, reserved_count, completed_count);

	/* Stock availability table — show BOM parts vs reserved quantities */
	uint64_t prj_ipn = prj_get_ipn(prj);
	char** bom_names = nullptr;
	size_t nboms = cache_get_bom_names_for_prj_version(cache, prj_ipn, prod_version, &bom_names);
	if( nboms > 0 && bom_names != nullptr ){
		Bom** bom = cache_get_bom_from_prj_version(cache, prj_ipn, prod_version, bom_names[0]);
		if( bom != nullptr ){
			char* bom_ver = nullptr;
			bom_get_latest_version_name(bom, &bom_ver);
			size_t nitems = bom_version_item_len(bom, bom_ver);

			if( nitems > 0 ){
				ImGui::Separator();
				ImGui::Text("Stock Availability (per BOM: %s)", bom_names[0]);

				static const ImGuiTableFlags stock_flags =
					ImGuiTableFlags_SizingStretchProp |
					ImGuiTableFlags_BordersOuter |
					ImGuiTableFlags_BordersV |
					ImGuiTableFlags_RowBg;

				if( ImGui::BeginTable("StockAvail", 5, stock_flags, ImVec2(0, 150)) ){
					ImGui::TableSetupColumn("Part MPN",  ImGuiTableColumnFlags_NoHide);
					ImGui::TableSetupColumn("Qty/Unit",  ImGuiTableColumnFlags_WidthFixed, 70);
					ImGui::TableSetupColumn("Stock",     ImGuiTableColumnFlags_WidthFixed, 70);
					ImGui::TableSetupColumn("Reserved",  ImGuiTableColumnFlags_WidthFixed, 80);
					ImGui::TableSetupColumn("Available", ImGuiTableColumnFlags_WidthFixed, 80);
					ImGui::TableHeadersRow();

					for( size_t bi = 0; bi < nitems; bi++ ){
						Item** item = bom_version_get_item(bom, bom_ver, bi);
						if( item == nullptr ) continue;
						uint64_t qty_per_unit = bom_item_get_q(item);
						Part** part = cache_bom_line_to_part(cache, item);
						if( part != nullptr ){
							char** mpn_ptr = part_get_mpn(part);
							uint64_t stock = part_get_q(part);
							int64_t reserved_stock = (int64_t)reserved_count * (int64_t)qty_per_unit;
							int64_t available = (int64_t)stock - reserved_stock;

							ImGui::TableNextRow();

							ImGui::TableSetColumnIndex(0);
							ImGui::Text("%s", mpn_ptr ? *mpn_ptr : "-");

							ImGui::TableSetColumnIndex(1);
							ImGui::Text("%lu", qty_per_unit);

							ImGui::TableSetColumnIndex(2);
							ImGui::Text("%lu", stock);

							ImGui::TableSetColumnIndex(3);
							ImGui::Text("%ld", reserved_stock);

							ImGui::TableSetColumnIndex(4);
							if( available < 0 ){
								ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%ld", available);
							}
							else {
								ImGui::Text("%ld", available);
							}

							if( mpn_ptr ) free_string(mpn_ptr);
							free_part(part);
						}
						free_item(item);
					}
					ImGui::EndTable();
				}
			}
			free_string(&bom_ver);
			free_bom(bom);
		}
		free_string_vec(bom_names, nboms);
	}

	ImGui::Separator();

	/* Produced units table */
	if( nproduced > 0 && produced != nullptr ){
		ImGui::Text("Produced Units");
		if( ImGui::BeginTable("ProducedUnits", 4, table_flags, ImVec2(0, 200)) ){
			ImGui::TableSetupColumn("Serial #", ImGuiTableColumnFlags_DefaultSort);
			ImGui::TableSetupColumn("Order ID", ImGuiTableColumnFlags_PreferSortAscending);
			ImGui::TableSetupColumn("Status",   ImGuiTableColumnFlags_WidthFixed, 80);
			ImGui::TableSetupColumn("Time Completed", ImGuiTableColumnFlags_PreferSortAscending);
			ImGui::TableHeadersRow();

			for( size_t i = 0; i < nproduced; i++ ){
				ProducedProject **pp = produced[i];
				int32_t serial = produced_project_get_serial_number(pp);
				int32_t order_id = produced_project_get_order_id(pp);
				uint64_t tc = produced_project_get_time_completed(pp);

				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				ImGui::Text("%d", serial);

				ImGui::TableSetColumnIndex(1);
				ImGui::Text("%d", order_id);

				ImGui::TableSetColumnIndex(2);
				if( tc != 0 ){
					ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "Completed");
				}
				else {
					ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "Reserved");
				}

				ImGui::TableSetColumnIndex(3);
				if( tc != 0 ){
					time_t t = (time_t)tc;
					ImGui::Text("%s", asctime( localtime(&t) ));
				}
				else {
					ImGui::Text("-");
				}
			}
			ImGui::EndTable();
		}
	}
	else {
		ImGui::Text("No produced units recorded for this version.");
	}

	/* Record Production section */
	ImGui::Separator();
	ImGui::Text("Record Production");

	/* Get all orders to pick from */
	static int selected_order_id = -1;
	ProductionOrder ***orders = nullptr;
	size_t norders = cache_get_all_orders(cache, &orders);

	/* Build label for selected order */
	const char *order_preview = "Select Order...";
	static char order_preview_buf[128] = {0};
	if( selected_order_id > 0 ){
		/* Find the selected order to build a descriptive preview */
		bool found = false;
		for( size_t i = 0; i < norders; i++ ){
			if( production_order_get_id(orders[i]) == selected_order_id ){
				char** req = production_order_get_requestor(orders[i]);
				int32_t st = production_order_get_status(orders[i]);
				snprintf(order_preview_buf, sizeof(order_preview_buf),
						 "#%d - %s (%s)", selected_order_id,
						 req ? *req : "-", prod_status_label(st));
				if( req ) free_string(req);
				found = true;
				break;
			}
		}
		if( !found ){
			snprintf(order_preview_buf, sizeof(order_preview_buf), "#%d", selected_order_id);
		}
		order_preview = order_preview_buf;
	}

	ImGui::SetNextItemWidth(300);
	if( ImGui::BeginCombo("##order_select", order_preview) ){
		for( size_t i = 0; i < norders; i++ ){
			int32_t oid = production_order_get_id(orders[i]);
			int32_t status = production_order_get_status(orders[i]);

			/* Only show Confirmed or InProgress orders */
			if( status != 2 && status != 3 ){
				continue;
			}

			/* Only show orders that have a line matching this project + version */
			size_t line_count = production_order_get_line_count(orders[i]);
			bool has_match = false;
			for( size_t li = 0; li < line_count; li++ ){
				char** line_mpn = production_order_get_line_project_mpn(orders[i], li);
				char** line_ver = production_order_get_line_project_version(orders[i], li);
				if( line_mpn && line_ver &&
					strcmp(*line_mpn, prj_pn) == 0 &&
					strcmp(*line_ver, prod_version) == 0 ){
					has_match = true;
				}
				if( line_mpn ) free_string(line_mpn);
				if( line_ver ) free_string(line_ver);
				if( has_match ) break;
			}
			if( !has_match ) continue;

			char** req = production_order_get_requestor(orders[i]);
			char label[128];
			snprintf(label, sizeof(label), "#%d - %s (%s)",
					 oid, req ? *req : "-", prod_status_label(status));
			if( req ) free_string(req);

			bool is_selected = (selected_order_id == oid);
			if( ImGui::Selectable(label, is_selected) ){
				selected_order_id = oid;
			}
			if( is_selected ){
				ImGui::SetItemDefaultFocus();
			}
		}
		ImGui::EndCombo();
	}

	ImGui::SameLine();
	static int record_qty = 1;
	ImGui::SetNextItemWidth(80);
	ImGui::InputInt("##record_qty", &record_qty);
	if( record_qty < 1 ) record_qty = 1;

	ImGui::SameLine();
	static bool show_error = false;
	static bool show_success = false;
	static int recorded_count = 0;
	static int failed_count = 0;
	if( ImGui::Button("Record") && selected_order_id > 0 ){
		recorded_count = 0;
		failed_count = 0;
		for( int q = 0; q < record_qty; q++ ){
			if( cache_create_produced(cache, prj_pn, prod_version, selected_order_id) ){
				recorded_count++;
			}
			else {
				failed_count++;
				break;
			}
		}
		if( failed_count > 0 ){
			show_error = true;
		}
		else {
			show_success = true;
		}
	}

	/* Error popup */
	if( show_error ){
		ImGui::OpenPopup("Record Error");
		show_error = false;
	}
	if( ImGui::BeginPopupModal("Record Error", nullptr, ImGuiWindowFlags_AlwaysAutoResize) ){
		ImGui::Text("Recorded %d of %d units before failure.", recorded_count, record_qty);
		ImGui::Text("Check that the order is active and has sufficient ordered quantity.");
		if( ImGui::Button("OK") ){
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	/* Success popup */
	if( show_success ){
		ImGui::OpenPopup("Record Success");
		show_success = false;
	}
	if( ImGui::BeginPopupModal("Record Success", nullptr, ImGuiWindowFlags_AlwaysAutoResize) ){
		ImGui::Text("Recorded %d production unit(s).", recorded_count);
		if( ImGui::Button("OK") ){
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndPopup();
	}

	/* Cleanup */
	if( norders > 0 && orders != nullptr ){
		free_production_order_vec(orders, norders);
	}
	if( nproduced > 0 && produced != nullptr ){
		free_produced_project_vec(produced, nproduced);
	}
	free_string(&prj_pn);
	free_string(&prod_version);
	prod_version = nullptr;
	free_prj(prj);
}

static void display_prj_node(DataCache **cache, uint64_t ipn, const char* pinned_version){
	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_None
						| ImGuiTreeNodeFlags_DrawLinesToNodes
						| ImGuiTreeNodeFlags_FramePadding;

	ImGui::TableNextRow();
	ImGui::TableNextColumn();

	Prj **prj = cache_get_prj(cache, ipn);

	if( nullptr != prj) {
		char *latest_version = nullptr;
		prj_get_latest_version_name(prj, &latest_version);
		bool is_selected = cache_is_selected_prj(cache, ipn);
		char *prjname = nullptr;
		prj_get_name(prj, &prjname);
		char *prj_pn = nullptr;
		prj_get_pn(prj, &prj_pn);
		// time_t time = prj_get_time_created(prj);
		time_t time = prj_get_time_mod(prj);
		// char *author = nullptr;
		// size_t author_len = 0;

		// if( latest_version != nullptr ){
        // 	prj_get_version_author(prj, latest_version, &author);
        // }

		/* Change selection flags if project is selected */
		if (is_selected) {
			node_flags |= ImGuiTreeNodeFlags_Selected;
		} else {
			node_flags &= ~ImGuiTreeNodeFlags_Selected;
		}



		/* Get number of subprojects */
		size_t nsubprj = prj_get_version_subprjs_len(prj, latest_version);
		if( nsubprj > 0) {
			/* Contains subprojects, need to get them as a list to run
			 * through recursively
			 */

			/* Get subproject IPNs */
			uint64_t *sub_ipns;
			size_t nsubprj = prj_get_version_subprjs_ipns(prj, latest_version, &sub_ipns);

			node_flags |= ImGuiTreeNodeFlags_OpenOnArrow |
                            ImGuiTreeNodeFlags_OpenOnDoubleClick |
                            ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_DrawLinesToNodes | ImGuiTreeNodeFlags_FramePadding;

			/* Check if has been clicked or not */
			bool open = ImGui::TreeNodeEx(prjname, node_flags);
			if( ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
				y_log_message(Y_LOG_LEVEL_DEBUG, "In display: Node %s clicked", prjname);
				cache_select_prj(cache, ipn);
			}

			/* Table display data */
			ImGui::TableNextColumn();
			ImGui::Text( asctime( localtime(&time)) );
			ImGui::TableNextColumn();
			/* Show pinned version if provided by parent, otherwise show latest */
			ImGui::Text(pinned_version != nullptr ? pinned_version : latest_version);

			/* Get subproject version strings for passing to children */
			char **sub_versions = nullptr;
			size_t nsub_versions = prj_get_version_subprjs_versions(prj, latest_version, &sub_versions);

			/* Subproject pointer to use in loop */
			Prj **subprj = nullptr;
			if (open) {
				for( size_t i = 0; i < nsubprj; i++) {
					subprj = cache_get_prj(cache, sub_ipns[i] );
					/* Recurse into subsequent subproject */
					if( nullptr != subprj ){
						const char* sub_ver = (sub_versions != nullptr && i < nsub_versions) ? sub_versions[i] : nullptr;
						display_prj_node(cache, sub_ipns[i], sub_ver);
					}
					/* Free the project, no longer needed */
					free_prj(subprj);
				}
				ImGui::TreePop();
			}
			if( sub_versions != nullptr ){
				free_string_vec(sub_versions, nsub_versions);
			}
			free_u64_vec(sub_ipns, nsubprj);
		}
		else {
			/* No more subprojects, can simply display the info */

			/* Setup node_flags for leaf */
			node_flags = ImGuiTreeNodeFlags_Leaf |
						 ImGuiTreeNodeFlags_NoTreePushOnOpen |
						 ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_DrawLinesToNodes;

			ImGui::TreeNodeEx(prjname, node_flags);

			/* Check if clicked */
			if( ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen() ){
				cache_select_prj(cache, ipn);
			}

			/* Table display data */
			ImGui::TableNextColumn();
			ImGui::Text( asctime( localtime(&time)) );
			ImGui::TableNextColumn();
			if( latest_version != nullptr) {
				ImGui::Text(latest_version);
			}
			else {
				ImGui::Text("N/A");
			}
			// ImGui::TableNextColumn();
			// if ( author_len != 0) {
			// 	ImGui::TextUnformatted(author);
			// }
			// else {
			// 	ImGui::TextUnformatted("N/A");
			// }
		}

		/* cleanup */
		// free(author);
		free_string(&prj_pn);
		free_string(&prjname);
		free_string(&latest_version);
		free_prj(prj);
	}
}

static void display_prj_node_flat(DataCache **cache, uint64_t ipn){
	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_None;

	ImGui::TableNextRow();
	ImGui::TableNextColumn();

	Prj **prj = cache_get_prj(cache, ipn);

	if( nullptr != prj) {
		char *latest_version = nullptr;
		prj_get_latest_version_name(prj, &latest_version);
		bool is_selected = cache_is_selected_prj(cache, ipn);
		char *prjname = nullptr;
		prj_get_name(prj, &prjname);
		char *prj_pn = nullptr;
		prj_get_pn(prj, &prj_pn);
		// time_t time = prj_get_time_created(prj);
		time_t time = (time_t)prj_get_time_mod(prj);
		// char *author = nullptr;
		// size_t author_len = 0;

		// if( latest_version != nullptr ){
        // 	prj_get_version_author(prj, latest_version, &author);
        // }

		/* Change selection flags if project is selected */
		if (is_selected) {
			node_flags |= ImGuiTreeNodeFlags_Selected;
		} else {
			node_flags &= ~ImGuiTreeNodeFlags_Selected;
		}

		/* Setup node_flags for leaf */
		node_flags = ImGuiTreeNodeFlags_Leaf |
						ImGuiTreeNodeFlags_NoTreePushOnOpen |
						ImGuiTreeNodeFlags_SpanFullWidth;

		ImGui::TreeNodeEx(prjname, node_flags);

		/* Check if clicked */
		if( ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen() ){
			cache_select_prj(cache, ipn);
		}

		/* Table display data */
		ImGui::TableNextColumn();
		ImGui::Text( asctime( localtime(&time)) );
		ImGui::TableNextColumn();
		if( latest_version != nullptr) {
			ImGui::Text(latest_version);
		}
		else {
			ImGui::Text("N/A");
		}
		// ImGui::TableNextColumn();
		// if ( author_len != 0) {
		// 	ImGui::TextUnformatted(author);
		// }
		// else {
		// 	ImGui::TextUnformatted("N/A");
		// }

		/* cleanup */
		// free(author);
		free_string(&prj_pn);
		free_string(&prjname);
		free_string(&latest_version);
		free_prj(prj);
	}
}

static void display_unit_cost_plot(DataCache **cache, Prj **prj, char *version) {
	static Prj **old_prj = nullptr;
	static char *old_version = nullptr;
	const double quantities[] = {1, 2, 5, 10, 25, 50, 100, 250, 1000, 2000, 5000, 10000, 20000};
	const size_t array_len = sizeof(quantities) / sizeof(double);
	static double costs[array_len];
	// printf("Array length = %ld\n", array_len);

    if( prj != nullptr && cache != nullptr && version != nullptr) {
		/* Calculate costs if not calculated before */
		if( (old_prj != prj) && (old_version != version) ){
			old_prj = prj;
			old_version = version;
			for (size_t i = 0; i < array_len; i++){
				costs[i] = cache_prj_get_unit_cost(cache, prj, version, (uint64_t)quantities[i]);
			}
		}

		float cost_width = ImGui::GetContentRegionAvail().x;
		if (ImChart::BeginChart("##unitprice_quantity", ImVec2(cost_width, 300), ImChartFlags_NoLegend)) {
			ImChart::SetupAxisX("Quantity", quantities[0], quantities[array_len - 1]);
			ImChart::SetupAxisScaleX(ImChartScale_Log10, ImChartAxisFlags_Engineering);
			ImChart::SetupAxisTicksX(quantities, array_len);
			ImChart::SetupAxisY("Unit Cost");
			ImChart::PlotLine("##quantity", quantities, costs, array_len, ImChartLineFlags_NoSmooth);
			// ImChart::PlotArea("##quantity", quantities, costs, array_len, ImChartLineFlags_NoSmooth);
			ImChart::EndChart();
		}
	}
}
