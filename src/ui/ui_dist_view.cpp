#include <cstdio>
#include <cstdlib>
#include <imgui.h>
#include <cstring>
#include <string>
#include <ui/ui_dist_view.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

static std::string selected_distributor;

static void show_dist_select_window(DataCache** cache);
static void dist_data_window(DataCache** cache);
static void dist_parts_tab(DataCache** cache, const char* dist_name);

void show_dist_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions) {

	if( ImGui::BeginTable("dist_view_split", 2, table_flags) ){

		ImGui::TableSetupColumn("##DistSearch", ImGuiTableColumnFlags_WidthFixed, 100);
		ImGui::TableSetupColumn("##DistInfo", ImGuiTableColumnFlags_WidthStretch);

		imgui_LockTableLayoutWithMinColumnWidth(300);
		ImGui::TableNextRow();

		ImGui::TableSetColumnIndex(0);
		ImVec2 search_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
									dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Distributor Selector", search_dimensions);
		if( nullptr != cache ){
			show_dist_select_window(cache);
		}
		ImGui::EndChild();

		ImGui::TableSetColumnIndex(1);
		ImVec2 info_dimensions = ImVec2(ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
										  dimensions.y - ImGui::GetStyle().WindowPadding.y);
		ImGui::BeginChild("Distributor Information", info_dimensions);
		if( nullptr != cache ){
			dist_data_window(cache);
		}
		ImGui::EndChild();
		ImGui::EndTable();
	}
}

static void show_dist_select_window(DataCache** cache) {

	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV |
								   ImGuiTableFlags_BordersOuterH |
								   ImGuiTableFlags_Resizable |
								   ImGuiTableFlags_RowBg |
								   ImGuiTableFlags_HighlightHoveredColumn |
								   ImGuiTableFlags_NoBordersInBody;

	ImGui::Text("Distributors");

	if( ImGui::BeginTable("distributors_list", 1, flags) ){
		ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_NoHide);
		ImGui::TableHeadersRow();

		char** names = nullptr;
		size_t nnames = cache_get_distributor_names(cache, &names);

		for( size_t i = 0; i < nnames; i++ ){
			if( names[i] == nullptr ) continue;

			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			bool is_selected = (selected_distributor == names[i]);

			ImGuiTreeNodeFlags node_flags = ImGuiTreeNodeFlags_Leaf |
											ImGuiTreeNodeFlags_NoTreePushOnOpen |
											ImGuiTreeNodeFlags_SpanFullWidth;
			if( is_selected ){
				node_flags |= ImGuiTreeNodeFlags_Selected;
			}

			ImGui::TreeNodeEx(names[i], node_flags);

			if( ImGui::IsItemClicked() ){
				selected_distributor = names[i];
			}
		}

		if( nnames > 0 ){
			free_string_vec(names, nnames);
		}
		ImGui::EndTable();
	}
}

static void dist_data_window(DataCache** cache) {
	ImGuiTabBarFlags tabbar_flags = ImGuiTabBarFlags_FittingPolicyScroll;

	if( !selected_distributor.empty() ){
		if( ImGui::BeginTabBar("Dist Info", tabbar_flags) ){
			if( ImGui::BeginTabItem("Parts") ){
				dist_parts_tab(cache, selected_distributor.c_str());
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
	}
	else {
		if( ImGui::BeginTabBar("Dist Info", tabbar_flags) ){
			if( ImGui::BeginTabItem("Parts") ){
				ImGui::Text("No Distributor selected");
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}
	}
}

static void dist_parts_tab(DataCache** cache, const char* dist_name) {

	static ImGuiTableFlags table_flags = ImGuiTableFlags_SizingStretchProp |
										 ImGuiTableFlags_Resizable |
										 ImGuiTableFlags_NoSavedSettings |
										 ImGuiTableFlags_BordersOuter |
										 ImGuiTableFlags_Sortable |
										 ImGuiTableFlags_SortMulti |
										 ImGuiTableFlags_ScrollY |
										 ImGuiTableFlags_BordersV |
										 ImGuiTableFlags_Reorderable |
										 ImGuiTableFlags_ContextMenuInBody;

	Part*** parts = nullptr;
	size_t nparts = cache_get_parts_from_dist(cache, dist_name, &parts);

	ImGui::Text("Distributor: %s  |  Parts: %zu", dist_name, nparts);
	ImGui::Separator();

	if( ImGui::BeginTable("DistParts", 6, table_flags) ){
		ImGui::TableSetupColumn("MPN", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Manufacturer", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Part Type", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("Dist P/N", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableSetupColumn("MOQ", ImGuiTableColumnFlags_PreferSortAscending);
		ImGui::TableHeadersRow();

		for( size_t i = 0; i < nparts; i++ ){
			Part** part = parts[i];
			if( part == nullptr ) continue;

			char** mpn_ptr   = part_get_mpn(part);
			char** mfg_ptr   = part_get_mfg(part);
			char** ptype_ptr = part_get_ptype(part);
			Lifecycle status = part_get_status(part);
			char** dpn_ptr   = part_get_dist_pn(part, dist_name);
			uint64_t moq     = part_dist_get_moq(part, dist_name);

			ImGui::TableNextRow();

			/* MPN */
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("%s", *mpn_ptr);

			/* Manufacturer */
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("%s", *mfg_ptr);

			/* Part Type */
			ImGui::TableSetColumnIndex(2);
			ImGui::Text("%s", *ptype_ptr);

			/* Status */
			ImGui::TableSetColumnIndex(3);
			switch( status ){
				case Lifecycle::Production:
					ImGui::Text("Production");
					break;
				case Lifecycle::Nrnd:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "NRND");
					break;
				case Lifecycle::LastTimeBuy:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Last Time Buy");
					break;
				case Lifecycle::Obsolete:
					ImGui::TextColored(ImVec4(1.0f, 0.0f, 0.0f, 1.0f), "Obsolete");
					break;
				case Lifecycle::Unknown:
				default:
					ImGui::TextColored(ImVec4(1.0f, 0.8117647f, 0.0f, 1.0f), "Unknown");
					break;
			}

			/* Dist P/N */
			ImGui::TableSetColumnIndex(4);
			if( dpn_ptr != nullptr ){
				ImGui::Text("%s", *dpn_ptr);
				free_string(dpn_ptr);
			}
			else {
				ImGui::Text("-");
			}

			/* MOQ */
			ImGui::TableSetColumnIndex(5);
			ImGui::Text("%lu", (unsigned long)moq);

			free_string(mpn_ptr);
			free_string(mfg_ptr);
			free_string(ptype_ptr);
		}
		ImGui::EndTable();
	}

	if( nparts > 0 ){
		free_part_vec(parts, nparts);
	}
}
