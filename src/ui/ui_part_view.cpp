#include "imgui_internal.h"
#include <cstdio>
#include <cstdlib>
#include <imgui.h>
#include <imchart.h>
#include <cstring>
#include <string>
#include <utility>
#include <misc/cpp/imgui_stdlib.h>
#include <ui/ui_part_view.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>
#include <vector>

#define PARTINFO_SPACING	300

static const char *part_status_str[(uint64_t)Lifecycle::MaxStatus] = {
	"Unknown",
	"Production",
	"NRND",
	"Last Time Buy",
	"Obsolete"
};

/* Info for part tab to show for open views*/
struct PartTabObj {
	Part** part; /* Part to display */
	bool   open;	/* Whether tab is open*/
	bool   edit_flag;   /* Whether part is being edited */
	Part** edit_part = nullptr; /* Working copy during edit */
	std::string edit_mpn;
	std::string edit_mfg;
	int         edit_status = 0;
	std::vector<std::pair<std::string, std::string>> edit_info;
	size_t      edit_info_orig_count = 0;
};

static std::vector<PartTabObj> part_tab_items;


static void show_part_select_window(DataCache **cache );
static void display_parts( DataCache** cache, char* ptype, bool* clicked );
static void part_analytic_tab(DataCache **cache, char *ptype);
static void part_data_window(DataCache **cache );
static void part_info_tab(DataCache **cache, char *ptype);
void        partinfo_window(DataCache** cache);
static void partinfo_tab(DataCache** cache, PartTabObj* tab);


void show_part_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions) {

	if( ImGui::BeginTable("view_split", 2, table_flags) ){

		ImGui::TableSetupColumn("##Search", ImGuiTableColumnFlags_WidthFixed, 100);
		ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_WidthStretch);

  		imgui_LockTableLayoutWithMinColumnWidth(300);
		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
		ImVec2 search_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
									dimensions.y - ImGui::GetStyle().WindowPadding.y);
		/* Show project view */
		ImGui::BeginChild("Part Type Selector", search_dimensions);
		if( nullptr != cache ){
			show_part_select_window(cache );
		}
		ImGui::EndChild();


		/* Info view on the right */
		ImGui::TableSetColumnIndex(1);
		ImVec2 info_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
		             					  dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Part Type Information", info_dimensions);

		/* Get selected part type cache info */
		if( nullptr != cache ){
			part_data_window( cache );
		}

		ImGui::EndChild();
		ImGui::EndTable();

	}
}

static void show_part_select_window(DataCache** cache ){

	const float TEXT_BASE_WIDTH = ImGui::CalcTextSize("A").x;

	/* The selected part type */
	char** selected = cache_get_selected_part_type(cache);



	/* Following does nothing; was copied from example code, forget what it was
	 * for or where it came from. Should pend deletion at some point, unless
	 * determined to be useful in some way */
#if 0
	int open_action = -1;
	if( open_action != -1 ){
		ImGui::SetNextItemOpen(open_action != 0);
	}
#endif

	/* Flags for Table */
	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV | \
								   ImGuiTableFlags_BordersOuterH | \
								   ImGuiTableFlags_Resizable | \
								   ImGuiTableFlags_RowBg | \
								   ImGuiTableFlags_HighlightHoveredColumn | \
								   ImGuiTableFlags_NoBordersInBody;

	ImGui::Text("Parts");

	/* Set colums, items in table */
	if( ImGui::BeginTable("parts", 2, flags)){
		/* First column will use default _WidthStretch when ScrollX is
		 * off and _WidthFixed when ScrollX is on */
		ImGui::TableSetupColumn("Type",   		ImGuiTableColumnFlags_NoHide);
//		ImGui::TableSetupColumn("Status",		ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
		ImGui::TableSetupColumn("Quantity",		ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 18.0f);
		ImGui::TableHeadersRow();

		ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_OpenOnArrow | \
										ImGuiTreeNodeFlags_OpenOnDoubleClick | \
										ImGuiTreeNodeFlags_SpanFullWidth;

		/* Cache header */
		ImGui::TableNextRow();
		ImGui::TableNextColumn();

		//size_t npart_types = cache_part_type_len(cache);
		char** ptypes;// = (char***) calloc( 1, sizeof(char*) );
		size_t npart_types = cache_get_part_type_names(cache, &ptypes);
		//printf("Number of part types: %u\n", npart_types);
		if( npart_types > 0 ){
			bool node_clicked = false;
			for( unsigned int i = 0; i < npart_types; i++ ){
				/* Check if item has been clicked */
				if ( ptypes != nullptr && ptypes[i] != nullptr ) {
					//printf("Ptype[%u]: %s\n", i, ptypes[i]);
					display_parts(cache, ptypes[i], &(node_clicked));
					bool part_type_selected = cache_is_selected_part_type(cache, ptypes[i]);
					if ( part_type_selected ){ //&& (selected != nullptr) && (*selected != nullptr) && strcmp(*selected, ptypes[i])) {
						// y_log_message(Y_LOG_LEVEL_DEBUG, "Part type %s is open", ptypes[i]);
						cache_select_part_type(cache, ptypes[i]);
					}
				}
			}
			free_string_vec(ptypes, npart_types);
		}
		ImGui::EndTable();
	}

}


void display_parts( DataCache** cache, char* ptype, bool* clicked ){
//	const std::lock_guard<std::mutex> lock(cmtx);

//	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_OpenOnArrow | \
									ImGuiTreeNodeFlags_OpenOnDoubleClick | \
									ImGuiTreeNodeFlags_SpanFullWidth;

	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_Leaf | \
				 ImGuiTreeNodeFlags_NoTreePushOnOpen | \
				 ImGuiTreeNodeFlags_SpanFullWidth;

	if( *clicked ){
		node_flags |= ImGuiTreeNodeFlags_Selected;
	}

	/* Cache header */
	ImGui::TableNextRow();
	ImGui::TableNextColumn();

	bool open = ImGui::TreeNodeEx(ptype, node_flags);

	/* Check if item has been clicked */
	if( ImGui::IsItemClicked() ){
		y_log_message(Y_LOG_LEVEL_DEBUG, "Part cache: type %s clicked", ptype);
		cache_select_part_type(cache, ptype);
	}

	ImGui::TableNextColumn();
	size_t nparts = cache_part_type_parts_len(cache, ptype);
	ImGui::Text("%d", nparts );

#if 0
	/* Display parts if node is open */
	if( open ){
		size_t nparts = cache_part_type_len( ptype );
		uint64_t* part_ipns = (uint64_t*)calloc(nparts, sizeof uint64_t);
		cache_get_part_ipns(ptype, &part_ipns);
		for( size_t i = 0; i < nparts; i++ ){
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			Part** part = cache_get_part(part_ipns[i]);
			if( nullptr != part ) {
				DisplayNode( cache, part );
			}
		}
		free(part_ipns);
		ImGui::TreePop();
	}

#endif
}

void DisplayNode( DataCache** cache, char* ptype, Part** part ){

	ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_Leaf | \
				 ImGuiTreeNodeFlags_NoTreePushOnOpen | \
				 ImGuiTreeNodeFlags_SpanFullWidth;


    /* Part fields, information gathering */
	uint64_t ipn = part_get_ipn( part );
    uint64_t q = part_get_q( part );
    Lifecycle status = part_get_status( part );
	char** mfg_ptr = part_get_mfg( part );
	char** mpn_ptr = part_get_mpn( part );

	char* mfg = *mfg_ptr;
	char* mpn = *mpn_ptr;



	if( cache_is_selected_part(cache, ptype, ipn) ){
		node_flags |= ImGuiTreeNodeFlags_Selected;
	}

	ImGui::TreeNodeEx(mpn, node_flags );

	/* Check if item has been clicked */
	if( ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen() ){
		y_log_message(Y_LOG_LEVEL_DEBUG, "Part cache: Node %s clicked", mpn);
		cache_select_part(cache, ptype, ipn);
	}

	unsigned int total = q;
	// for( unsigned int i = 0; i < node->inv_len; i++ ){
	// 	total += node->inv[i].q;
	// }

	ImGui::TableNextColumn();

	/* Get text strings for part status */
	switch ( status ) {
		case Lifecycle::Production:
			ImGui::Text("Production");
			break;
		// case pstat_low_stock:
		// 	ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Low Stock");
		// 	break;
		// case pstat_unavailable:
		// 	ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Unavailable");
		// 	break;
		case Lifecycle::Nrnd:
			ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Not Recommended for New Designs");
			break;
		case Lifecycle::LastTimeBuy:
			ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Last Time Buy");
			break;
		case Lifecycle::Obsolete:
			ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Obsolete");
			break;
		case Lifecycle::Unknown:
		default:
			/* FALLTHRU */
			ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Unknown");
			break;
	}


	ImGui::TableNextColumn();
	ImGui::Text("%d", total);
}


static void part_data_window(DataCache** cache ){
	/* Show BOM/Information View */
	ImGuiTabBarFlags tabbar_flags = ImGuiTabBarFlags_FittingPolicyScroll;

	char** ptype = cache_get_selected_part_type(cache);

	if( ptype != nullptr && *ptype != nullptr ){

		if( ImGui::BeginTabBar("Part Info", tabbar_flags ) ){
			if( ImGui::BeginTabItem("Analytics") ){
				part_analytic_tab( cache, *ptype );
				ImGui::EndTabItem();
			}
			if( ImGui::BeginTabItem("Info") ){
				part_info_tab( cache, *ptype );
				ImGui::EndTabItem();
			}
			for (auto p = part_tab_items.begin(); p != part_tab_items.end();) {
				ImGuiTabItemFlags f = ImGuiTabItemFlags_NoCloseWithMiddleMouseButton;
				if ( p->edit_flag ) {
					f |= ImGuiTabItemFlags_UnsavedDocument;
				}
				char** name = part_get_mpn(p->part);

				if ( ImGui::BeginTabItem(*name, &p->open, f) ) {
					partinfo_tab(cache, &(*p));
					ImGui::EndTabItem();
				}
				if ( !p->open ) {
					y_log_message(Y_LOG_LEVEL_INFO, "Closing part tab item: %s", *name);
					if ( p->edit_part ) {
						free_part(p->edit_part);
					}
					free_part(p->part);
					p = part_tab_items.erase(p);
				}
				else {
					++p;
				}
				free_string(name);
			}

			ImGui::EndTabBar();
		}

		if( ptype != nullptr ){
			free_string(ptype);
		}
	}
	else {
		if( ImGui::BeginTabBar("Part Info", tabbar_flags ) ){
			if( ImGui::BeginTabItem("Analytics") ){
				ImGui::Text("No Part Type selected");
				ImGui::EndTabItem();
			}
			if( ImGui::BeginTabItem("Info") ){
				ImGui::Text("No Part Type selected");
				ImGui::EndTabItem();
			}

			ImGui::EndTabBar();
		}
	}
}

static void part_analytic_tab(DataCache **cache, char *ptype){

	static std::string last_type = "";
	static size_t nparts = 0;
	static double parts_count_lifecycle[(uint64_t)Lifecycle::MaxStatus] = {0};
	std::vector<Part**> lowstock_parts;
	static Part ***parts = nullptr;
	/* Check if cache is valid */
	if( nullptr != cache ){

		/* Getting parts each time isn't great, but could be helpful for updates */
		nparts = cache_ptype_get_all_parts(cache, ptype, &parts);

		/* Check if already retrieved data from this project */
		if( last_type != ptype ){
			/* Grab new data */

			/* Calculate number of parts for each lifecycle status */
			for( uint64_t i = 0; i < (uint64_t)Lifecycle::MaxStatus; i++) {
				int64_t tmp = get_ptype_parts_lifecycle(cache, ptype, nullptr, (Lifecycle)i);
				// printf("Part lifecycle[%u] = %ld\n", i, tmp);
				parts_count_lifecycle[i] = (double)tmp;
			}

			/* Replay chart animations for new part type */
			ImChart::ResetAnimations();

			/* Save last ipn */
			last_type = ptype;
		}

		/* Calculate the number of parts that are below a threshold. Should be dynamically calculated
	     * in the future, but this is fine for now.
		 */
		const uint64_t low_part_threshold = 10;
		for( size_t i = 0; i < nparts; i++){
			Part ** p = parts[i];
			uint64_t q = 0;
			cache_get_part_all_sensor_quantity(cache, ptype, part_get_ipn(p), &q);
			if (q < low_part_threshold) {
				lowstock_parts.push_back(p);
			}
		}


		/* Show information about project with selections for versions etc */
		ImGui::Text("Part Analytics Tab");
		ImGui::Separator();

		ImGui::Text("Type: %s", ptype);
		ImGui::Text("Number of unique parts: %d", nparts);

		ImGui::Spacing();



		/* Part lifecycle Display */
		float chart_width = ImGui::GetContentRegionAvail().x;
		if (ImChart::BeginChart("##part_status_pichart", ImVec2(chart_width, 300), ImChartFlags_NoAxes | ImChartFlags_NoGrid)) {
			ImChart::SetupLegend(ImChartLocation_West, ImChartLegendFlags_Outside);
			ImChart::PlotPie(part_status_str, parts_count_lifecycle, (int)Lifecycle::MaxStatus, 0.5, 0.5, 0.4, ImChartPieFlags_NoLabels);
			ImChart::EndChart();
		}

		ImGui::Separator();

		static int64_t nmissing_parts = 0;


		if( !lowstock_parts.empty()) {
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
			ImGui::Text("The following parts are in low quantity");
			if( ImGui::BeginTable("LowStockParts", 4, table_flags) ){
				ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("MPN", ImGuiTableColumnFlags_PreferSortAscending);
				//ImGui::TableSetupColumn("Lifecycle", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableSetupColumn("Quantitiy", ImGuiTableColumnFlags_PreferSortAscending);
				ImGui::TableHeadersRow();

				std::vector<Part **>::iterator lowstock_itr;
				for (lowstock_itr = lowstock_parts.begin(); lowstock_itr != lowstock_parts.end(); lowstock_itr++) {
					Part** part = *lowstock_itr;
					uint64_t q = 0;
					cache_get_part_all_sensor_quantity(cache, ptype, part_get_ipn(part), &q);
					Lifecycle lifecycle = part_get_status(part);

					char** mfg_ptr   = part_get_mfg(part);
					char** mpn_ptr   = part_get_mpn(part);

					char* mfg   = *mfg_ptr;
					char* mpn   = *mpn_ptr;

					ImGui::TableNextRow();

					ImGui::TableNextColumn();

					ImGui::Text("%s", mfg);

					ImGui::TableNextColumn();
					ImGui::Text("%s", mpn);

					ImGui::TableNextColumn();
					ImGui::Text("%u", q);

					free_string(mfg_ptr);
					free_string(mpn_ptr);
					// free_part(part);
				}
				lowstock_parts.clear();
				ImGui::EndTable();
			}
		}
		free_part_vec(parts, nparts);
		
	}
	else {
		ImGui::Text("Part Type cache is invalid");
	}
}

static void part_info_tab(DataCache **cache, char *ptype){

	Part** selected_item = nullptr;


	ImGui::Text("Project BOM Tab");

	/* Part Specific table view */

	static ImGuiTableFlags table_flags = ImGuiTableFlags_SizingStretchProp | \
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

	if( ImGui::BeginTable("Part", 5, table_flags ) ){
		ImGui::TableSetupColumn("P/N", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Quantitiy", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Type", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_PreferSortAscending);

		ImGui::TableHeadersRow();

		if( nullptr != cache && nullptr != ptype ){

			// y_log_message(Y_LOG_LEVEL_DEBUG, "Part info tab ptype: %s", ptype);
			size_t nparts = cache_part_type_parts_len( cache, ptype );
			uint64_t* part_ipns = (uint64_t*)calloc(nparts, sizeof(uint64_t));
			size_t check_nparts = cache_get_part_ipns(cache, ptype, &part_ipns);
			if (check_nparts == nparts) {
				bool selected = false;

				/* Used for selecting specific item in BOM */
				char part_mpn_label[64]; /* May need to change size at some point */
				struct Part** part = nullptr;

				for( size_t i = 0; i < nparts; i++){
					ImGui::TableNextRow();

					//printf("Part type: %s, ipn: %u", ptype, part_ipns[i]);
					part = cache_get_part(cache, ptype, part_ipns[i]);

					if( part != nullptr ){

						/* Part fields, information gathering */
						uint64_t ipn = part_get_ipn( part );
						uint64_t q = 0;
						Lifecycle status = part_get_status( part );
						char** mfg_ptr = part_get_mfg( part );
						char** mpn_ptr = part_get_mpn( part );

						char* mfg = *mfg_ptr;
						char* mpn = *mpn_ptr;

						/* Get quantity from sensors */
						if( !cache_get_part_all_sensor_quantity( cache, ptype, ipn, &q ) ){
							y_log_message(Y_LOG_LEVEL_ERROR, "Could not get quantity for %s:%u", ptype, ipn);
						}

						/* Part number */
						ImGui::TableSetColumnIndex(0);
						snprintf(part_mpn_label, 64, "%s", mpn);
						ImGui::Selectable(part_mpn_label, &selected, ImGuiSelectableFlags_SpanAllColumns);

						/* Manufacturer */
						ImGui::TableSetColumnIndex(1);
						ImGui::Text("%s", mfg );

						/* Quantity */
						ImGui::TableSetColumnIndex(2);
						//unsigned int total = 0;
						// for( unsigned int i = 0; i < part->inv_len; i++ ){
						// 	total += part->inv[i].q;
						// }
						ImGui::Text("%d", q );

						/* Type */
						ImGui::TableSetColumnIndex(3);
						ImGui::Text("%s", ptype);

						/* Status */
						ImGui::TableSetColumnIndex(4);
						switch ( status ) {
							case Lifecycle::Production:
								ImGui::Text("Production");
								break;
							// case pstat_low_stock:
							// 	ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Low Stock");
							// 	break;
							// case pstat_unavailable:
							// 	ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Unavailable");
							// 	break;
							case Lifecycle::Nrnd:
								ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Not Recommended for New Designs");
								break;
							case Lifecycle::LastTimeBuy:
								ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Last Time Buy");
								break;
							case Lifecycle::Obsolete:
								ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Obsolete");
								break;
							case Lifecycle::Unknown:
							default:
								/* FALLTHRU */
								ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Unknown");
								break;
						}


						if( selected ){

							y_log_message(Y_LOG_LEVEL_DEBUG, "%s was selected", mpn);
							cache_unselect_part(cache);
							printf("Selected: %s:%lu\n", ptype, ipn);
							cache_select_part(cache, ptype, ipn);
							/* Open popup for part info */
							ImGui::OpenPopup("PartInfo");
							/* Add to tab items */
							PartTabObj new_tab = {
								.part = cache_get_part(cache, ptype, ipn),
								.open = true,
								.edit_flag = false,
								.edit_mpn = ""
							};
							part_tab_items.push_back(new_tab);

							selected = false;
						}

		//				if( nullptr != part ){
		//					free_part_t( part );
		//					part = nullptr;
		//				}
						free_string(mfg_ptr);
						free_string(mpn_ptr);
						free_part(part);
					}
					else {
						y_log_message(Y_LOG_LEVEL_ERROR, "Part was not able to be found in cache for ptype: %s, ipn: %u", ptype, part_ipns[i]);
					}
				}
			}
			/* Popup window for Part info */
			// partinfo_window( cache );
			free_u64_vec(part_ipns, nparts);
		}
		else{
			y_log_message(Y_LOG_LEVEL_ERROR, "Issue getting selected item for part type info tab");
		}
		ImGui::EndTable();
	}
}

void partinfo_window( DataCache** cache ){
	/* Popup window for Part info */
	Part** selected_item = cache_get_selected_part(cache);
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
	if( ImGui::BeginPopupModal("PartInfo", NULL, ImGuiWindowFlags_AlwaysAutoResize) ){
		ImGui::Text("Part Info");
		ImGui::Separator();

		if( NULL != selected_item ){

			uint64_t ipn = part_get_ipn( selected_item );
			uint64_t q = 0;// = part_get_q( selected_item );
			Lifecycle status = part_get_status( selected_item );
			char** mfg_ptr = part_get_mfg( selected_item );
			char** mpn_ptr = part_get_mpn( selected_item );
			char** ptype = part_get_ptype( selected_item );
			char* mfg = *mfg_ptr;
			char* mpn = *mpn_ptr;

			if( !cache_get_part_all_sensor_quantity( cache, *ptype, ipn, &q ) ){
				y_log_message(Y_LOG_LEVEL_ERROR, "Could not get quantity for %s:%u", *ptype, ipn);
			}

			ImGui::Text("Part Number:");
			ImGui::SameLine(PARTINFO_SPACING);
			ImGui::Text("%s", mpn);
			free_string(mpn_ptr);

			ImGui::Text("Part Status:");
			ImGui::SameLine(PARTINFO_SPACING);
			switch ( status ) {
				case Lifecycle::Production:
					ImGui::Text("Production");
					break;
				// case pstat_low_stock:
				// 	ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Low Stock");
				// 	break;
				// case pstat_unavailable:
				// 	ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Unavailable");
				// 	break;
				case Lifecycle::Nrnd:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Not Recommended for New Designs");
					break;
				case Lifecycle::LastTimeBuy:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Last Time Buy");
					break;
				case Lifecycle::Obsolete:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),"Obsolete");
					break;
				case Lifecycle::Unknown:
				default:
					/* FALLTHRU */
					ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f),"Unknown");
					break;
			}
			ImGui::Text("Part Fields:");
			ImGui::Indent();
			size_t ninfo = part_info_get_len(selected_item);
			char** info_fields;
			part_get_info_keys(selected_item, &info_fields);
			for( unsigned int i = 0 ; i < ninfo; i++ ){
				char** val = part_get_info_val( selected_item, info_fields[i] );
				ImGui::Text("%s", info_fields[i] );
				ImGui::SameLine(PARTINFO_SPACING);
				ImGui::Text("%s", *val);

				free_string(val);
			}

			if( ninfo ){
            	free_string_vec(info_fields, ninfo);
            }

			ImGui::Unindent();
			ImGui::Spacing();

			/* Get all sensors related to part */
			// Sensor** sensors;
			// usize_t nsensors = cache_part_get_all_sensor(cache, *ptype, ipn, &sensors );

			// ImGui::Text("Inventory");
			// if( nsensors > 0) {
			// 	for( usize_t i = 0; i < nsensors; i++ ) {
			// 		ImGui::Text()
			// 	}
			// }


			ImGui::Text("");
			ImGui::Indent();

			ImGui::Unindent();
			ImGui::Spacing();

			ImGui::Text("Distributor P/Ns:");
			ImGui::Indent();

			size_t ndist = part_dist_get_len(selected_item);
			char** dist_names;
			dist_names = part_dist_get_names(selected_item);
			for( unsigned int i = 0; i <  ndist; i++ ){
				char** dist_pn = part_get_dist_pn(selected_item, dist_names[i]);
				ImGui::Text("%s", dist_names[i]);
				ImGui::SameLine(PARTINFO_SPACING);
				ImGui::Text("%s", *dist_pn );


				ImGui::Text("Price Breaks:");
				ImGui::Indent();

				//size_t nbreaks = part_get_dist_pb_len(selected_item, dist_names[i]);
				uint64_t *pbreaks;
				size_t nbreaks = part_dist_get_pb_quantities(selected_item, dist_names[i], &pbreaks);
				for( unsigned int j = 0; j < nbreaks; j++ ){
					ImGui::Text("Quantity: %ld:", pbreaks[j]);
					ImGui::SameLine(PARTINFO_SPACING);
					ImGui::Text("Price: $%0.6lf", part_dist_get_pb(selected_item, dist_names[i], pbreaks[j]) );
				}
				ImGui::Unindent();
				ImGui::Spacing();

				free_u64_vec(pbreaks, nbreaks);
				free_string(dist_pn);
			}
			if( ndist ) {
				free_string_vec(dist_names, ndist);
			}

			ImGui::Unindent();
			ImGui::Spacing();



		}
		else{
			ImGui::Text("Part Number not found");
		}

		ImGui::Separator();

		if( ImGui::Button("OK", ImVec2(120,0))){
			if( nullptr != selected_item ){
				selected_item = nullptr;
			}

			ImGui::CloseCurrentPopup();
		}
		ImGui::SetItemDefaultFocus();

		ImGui::EndPopup();
	}

}

static void partinfo_tab(DataCache** cache, PartTabObj* tab) {
	Part** selected_item = tab->part;
	if ( NULL != selected_item ) {

		uint64_t   ipn     = part_get_ipn(selected_item);
		uint64_t   q       = 0;    // = part_get_q( selected_item );
		Lifecycle status  = part_get_status(selected_item);
		char**     mfg_ptr = part_get_mfg(selected_item);
		char**     mpn_ptr = part_get_mpn(selected_item);
		char**     ptype   = part_get_ptype(selected_item);
		char*      mfg     = *mfg_ptr;
		char*      mpn     = *mpn_ptr;


		std::string id = "Part Info";
		id += *ptype;
		id += mfg;
		id += mpn;

		ImGui::BeginChild(id.c_str(), ImGui::GetContentRegionAvail(), ImGuiChildFlags_None,
						ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse);
		ImGui::SeparatorText("Part Info");

		if ( !tab->edit_flag ) {
			if ( ImGui::Button("Edit") ) {
				tab->edit_flag = true;
				tab->edit_mpn = mpn;
				tab->edit_mfg = mfg;
				tab->edit_status = (int)status;

				/* Copy part for editing */
				tab->edit_part = new_part(0, (uint64_t)status, mpn, mfg, *ptype);
				part_set_ipn(tab->edit_part, ipn);

				/* Copy info fields */
				tab->edit_info.clear();
				size_t ninfo_init = part_info_get_len(selected_item);
				char** info_keys_init;
				part_get_info_keys(selected_item, &info_keys_init);
				for ( unsigned int i = 0; i < ninfo_init; i++ ) {
					char** val = part_get_info_val(selected_item, info_keys_init[i]);
					part_add_info(tab->edit_part, info_keys_init[i], *val);
					tab->edit_info.push_back({info_keys_init[i], *val});
					free_string(val);
				}
				tab->edit_info_orig_count = ninfo_init;
				if ( ninfo_init ) {
					free_string_vec(info_keys_init, ninfo_init);
				}

				/* Copy distributors */
				size_t ndist_init = part_dist_get_len(selected_item);
				char** dnames_init = part_dist_get_names(selected_item);
				for ( unsigned int i = 0; i < ndist_init; i++ ) {
					char** dpn = part_get_dist_pn(selected_item, dnames_init[i]);
					part_add_dist(tab->edit_part, dnames_init[i], *dpn);
					uint64_t* pbreaks;
					size_t npb = part_dist_get_pb_quantities(selected_item, dnames_init[i], &pbreaks);
					for ( unsigned int j = 0; j < npb; j++ ) {
						double price = part_dist_get_pb(selected_item, dnames_init[i], pbreaks[j]);
						part_dist_add_pb(tab->edit_part, dnames_init[i], price, pbreaks[j]);
					}
					free_u64_vec(pbreaks, npb);
					free_string(dpn);
				}
				if ( ndist_init ) {
					free_string_vec(dnames_init, ndist_init);
				}
			}
		} else {
			if ( ImGui::Button("Save") ) {
				/* Apply edited values to the copy */
				char* tmp;
				tmp = strdup(tab->edit_mpn.c_str());
				part_set_mpn(tab->edit_part, &tmp);
				tmp = strdup(tab->edit_mfg.c_str());
				part_set_mfg(tab->edit_part, &tmp);
				part_set_status(tab->edit_part, (Lifecycle)tab->edit_status);
				for ( auto& kv : tab->edit_info ) {
					if ( !kv.first.empty() ) {
						part_add_info(tab->edit_part, kv.first.c_str(), kv.second.c_str());
					}
				}
				uint64_t save_result = cache_edit_part(cache, *ptype, tab->edit_part);
				if ( save_result != 0 ) {
					/* Success - swap copy into tab, free original */
					free_part(tab->part);
					tab->part = tab->edit_part;
					selected_item = tab->part;
					tab->edit_part = nullptr;
					tab->edit_flag = false;
				} else {
					ImGui::OpenPopup("Save Error");
				}
			}
			ImGui::SameLine();
			if ( ImGui::Button("Cancel") ) {
				free_part(tab->edit_part);
				tab->edit_part = nullptr;
				tab->edit_flag = false;
			}
			if ( ImGui::BeginPopupModal("Save Error", NULL, ImGuiWindowFlags_AlwaysAutoResize) ) {
				ImGui::Text("Failed to save part changes.");
				ImGui::Spacing();
				ImGui::Text("Part Type: %s", *ptype);
				ImGui::Text("IPN: %lu", ipn);
				ImGui::Text("MPN: %s", tab->edit_mpn.c_str());
				ImGui::Spacing();
				ImGui::TextWrapped("The cache or server rejected the edit. "
				                   "Check that the part type exists and the server is reachable.");
				ImGui::Spacing();
				if ( ImGui::Button("OK") ) {
					ImGui::CloseCurrentPopup();
				}
				ImGui::EndPopup();
			}
		}


		if ( !cache_get_part_all_sensor_quantity(cache, *ptype, ipn, &q) ) {
			y_log_message(Y_LOG_LEVEL_ERROR, "Could not get quantity for %s:%u", *ptype, ipn);
		}
		std::string table_name_id = "Part Info for ";
		table_name_id += *ptype;
		table_name_id += "|";
		table_name_id +=  mpn;
		if ( ImGui::BeginTable(table_name_id.c_str(), 2, ImGuiTableFlags_BordersInner) ) {
			ImGui::TableSetupColumn("##Name", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_NoHide
			                                      | ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);

			ImGui::Text("Part Type");

			ImGui::TableSetColumnIndex(1);

			ImGui::Text("%s", *ptype);
			ImGui::TableNextRow();

			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Part Number");
			ImGui::TableSetColumnIndex(1);

			if ( tab->edit_flag ) {
				ImGui::InputText("##edit_mpn", &tab->edit_mpn);
			} else {
				ImGui::Text("%s", mpn);
			}
			free_string(mpn_ptr);
			ImGui::TableNextRow();

			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Manufacturer");
			ImGui::TableSetColumnIndex(1);
			if ( tab->edit_flag ) {
				ImGui::InputText("##edit_mfg", &tab->edit_mfg);
			} else {
				ImGui::Text("%s", mfg);
			}
			free_string(mfg_ptr);
			ImGui::TableNextRow();


			ImGui::TableSetColumnIndex(0);
			ImGui::Text("Lifecycle Status");
			ImGui::TableSetColumnIndex(1);

			if ( tab->edit_flag ) {
				ImGui::Combo("##edit_status", &tab->edit_status,
				             part_status_str, (int)Lifecycle::MaxStatus);
			} else {
				switch ( status ) {
					case Lifecycle::Production:
						ImGui::Text("Production");
						break;
					case Lifecycle::Nrnd:
						ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f),
						                   "Not Recommended for New Designs");
						break;
					case Lifecycle::LastTimeBuy:
						ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Last Time Buy");
						break;
					case Lifecycle::Obsolete:
						ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Obsolete");
						break;
					case Lifecycle::Unknown:
					default:
						/* FALLTHRU */
						ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f), "Unknown");
						break;
				}
			}

			// ImGui::TableNextRow();


			// ImGui::TableSetColumnIndex(0);
			// ImGui::TableSetColumnIndex(1);
			// ImGui::TableNextRow();

			ImGui::EndTable();
		}


		ImGui::SeparatorText("Part Fields");
		if ( ImGui::BeginTable((table_name_id + "pfields").c_str(), 2, ImGuiTableFlags_BordersInner) ) {
			ImGui::TableSetupColumn("##Name", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed);
			ImGui::TableSetupColumn("##Info", ImGuiTableColumnFlags_NoHide
			                                      | ImGuiTableColumnFlags_WidthStretch);

			size_t ninfo = part_info_get_len(selected_item);
			char** info_fields;
			part_get_info_keys(selected_item, &info_fields);
			if ( tab->edit_flag ) {
				unsigned int i = 0;
				while ( i < tab->edit_info.size() ) {
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					if ( i < tab->edit_info_orig_count ) {
						ImGui::Text("%s", tab->edit_info[i].first.c_str());
					} else {
						std::string key_id = "##edit_info_key_" + std::to_string(i);
						ImGui::InputText(key_id.c_str(), &tab->edit_info[i].first);
					}
					ImGui::TableSetColumnIndex(1);
					std::string val_id = "##edit_info_val_" + std::to_string(i);
					ImGui::InputText(val_id.c_str(), &tab->edit_info[i].second);
					if ( i >= tab->edit_info_orig_count ) {
						ImGui::SameLine();
						std::string rm_id = "X##rm_info_" + std::to_string(i);
						if ( ImGui::Button(rm_id.c_str()) ) {
							tab->edit_info.erase(tab->edit_info.begin() + i);
							continue;
						}
					}
					i++;
				}
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);
				if ( ImGui::Button("+ Add Field") ) {
					tab->edit_info.push_back({"", ""});
				}
			} else {
				for ( unsigned int i = 0; i < ninfo; i++ ) {
					char** val = part_get_info_val(selected_item, info_fields[i]);
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);

					ImGui::Text("%s", info_fields[i]);
					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%s", *val);

					free_string(val);
				}
			}

			if ( ninfo ) {
				free_string_vec(info_fields, ninfo);
			}

			ImGui::EndTable();
		}


		/* Get all sensors related to part */
		ImGui::SeparatorText("Sensors");
		Sensor*** sensors;
		size_t   nsensors = cache_part_get_all_sensor(cache, *ptype, ipn, &sensors);
		if( nsensors > 0 ) {
			if ( ImGui::BeginTable((table_name_id + "sensors").c_str(), 2, ImGuiTableFlags_BordersInner) ) {
				ImGui::TableSetupColumn("Serial Number", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("Quantity", ImGuiTableColumnFlags_NoHide
				                                        | ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();
				ImGui::TableNextRow();
				ImGui::TableSetColumnIndex(0);

				char**   sensor_serial;
				uint64_t quantity;
				for ( size_t i = 0; i < nsensors; i++ ) {
					sensor_serial = sensor_get_serial(sensors[i]);
					quantity = sensor_get_quantity(sensors[i]);

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%s", *sensor_serial);
					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%lu", quantity);

					free_string(sensor_serial);
				}
				ImGui::EndTable();
			}
			free_sensor_vec(sensors, nsensors);
		}
		else {
			ImGui::Text("No Sensors Found");
		}

		ImGui::SeparatorText("Distributors");
		size_t ndist = part_dist_get_len(selected_item);
		char** dist_names;
		dist_names = part_dist_get_names(selected_item);
		if ( ndist > 0 ) {
			if ( ImGui::BeginTable((table_name_id + "distrubutors").c_str(), 2, ImGuiTableFlags_BordersInner) ) {
				ImGui::TableSetupColumn("Distributor Name", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("Price Breaks", ImGuiTableColumnFlags_NoHide
				                                        | ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableHeadersRow();

				for ( unsigned int i = 0; i < ndist; i++ ) {
					char** dist_pn = part_get_dist_pn(selected_item, dist_names[i]);

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);

					ImGui::Text("%s", dist_names[i]);
					ImGui::TableSetColumnIndex(1);

					ImGui::Text("%s", *dist_pn);

					// ImGui::TableNextRow();
					// ImGui::TableSetColumnIndex(1);
					ImGui::SeparatorText("Price Breaks");
					ImGui::Indent();

					uint64_t* pbreaks;
					size_t    nbreaks = part_dist_get_pb_quantities(selected_item, dist_names[i], &pbreaks);

					if ( ImGui::BeginTable((table_name_id + "distrubutors").c_str(), 2, ImGuiTableFlags_BordersInner) ) {
						ImGui::TableSetupColumn("Distributor Name", ImGuiTableColumnFlags_NoHide|ImGuiTableColumnFlags_WidthFixed);
						ImGui::TableSetupColumn("Price Breaks", ImGuiTableColumnFlags_NoHide
																| ImGuiTableColumnFlags_WidthStretch);
						ImGui::TableHeadersRow();

						for ( unsigned int j = 0; j < nbreaks; j++ ) {
							ImGui::TableNextRow();
							ImGui::TableSetColumnIndex(0);
							ImGui::Text("Quantity: %ld:", pbreaks[j]);
							ImGui::TableSetColumnIndex(1);
							ImGui::Text("Price: $%0.6lf", part_dist_get_pb(selected_item, dist_names[i], pbreaks[j]));
						}
						ImGui::EndTable();
					}
					ImGui::Unindent();
					// ImGui::Spacing();

					free_u64_vec(pbreaks, nbreaks);
					free_string(dist_pn);
				}
				free_string_vec(dist_names, ndist);

				ImGui::EndTable();
			}
		}
		else {
			ImGui::Text("No Distributor Information Found");
		}

		ImGui::EndChild();
	}
	else {
		ImGui::Text("Part Number not found");
	}

}
