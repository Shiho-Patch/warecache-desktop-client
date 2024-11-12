#include <cstdio>
#include <cstdlib>
#include <imgui.h>
#include <implot.h>
#include <misc/cpp/imgui_stdlib.h>
#include <string>
#include <time.h>
#include <ui/ui_prj_view.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

#define PRJINFO_SPACING 200

static void show_prj_select_window(DataCache **cache);
static void prj_data_window(DataCache **cache);
static void prj_info_tab( DataCache** cache );
static void prj_bom_tab( DataCache **cache );
static void display_prj(DataCache **cache);
static void display_prj_node(DataCache **cache, uint64_t ipn);

void show_prj_view( DataCache** cache, ImGuiTableFlags table_flags ){
	if( ImGui::BeginTable("view_split", 2, table_flags) ){
		/* get lock for project cache */
		//cache->getmutex(true);
		ImGui::TableNextRow();

		/* Project view on the left */
		ImGui::TableSetColumnIndex(0);
		/* Show project view */
		ImGui::BeginChild("Project Selector", ImVec2(ImGui::GetContentRegionAvail().x * 0.95f, ImGui::GetContentRegionAvail().y * 0.95f ));
		if( nullptr != cache ){
			if( cache_prj_len( cache ) != 0 ){
				show_prj_select_window(cache);
			}
			else {
				/* No projects exist, display that to make it obvious */
				ImGui::Text("No projects exist in the database. Please create a new project.");
			}
		}
		ImGui::EndChild();

		/* Info view on the right */
		ImGui::TableSetColumnIndex(1);
		ImGui::BeginChild("Project Information", ImVec2(ImGui::GetContentRegionAvail().x * 0.95f, ImGui::GetContentRegionAvail().y*0.95f));

		/* Get selected project */
		if( nullptr != cache ){
			if( __builtin_expect( cache_prj_len( cache ) > 0, 1 ) &&  (nullptr != cache_get_selected_prj( cache ) ) ){
				//prj_data_window( cache );
			}
		}

		ImGui::EndChild();
		ImGui::EndTable();	
		//cache->releasemutex();
	}
}

static void show_prj_select_window(DataCache **cache){
	const float TEXT_BASE_WIDTH = ImGui::CalcTextSize("A").x;

	/* Flags for Table */
	static ImGuiTableFlags flags = ImGuiTableFlags_BordersV | \
								   ImGuiTableFlags_BordersOuterH | \
								   ImGuiTableFlags_Resizable | \
								   ImGuiTableFlags_RowBg | \
								   ImGuiTableFlags_NoBordersInBody | \
								   ImGuiTreeNodeFlags_OpenOnArrow | \
								   ImGuiTreeNodeFlags_OpenOnDoubleClick | \
								   ImGuiTreeNodeFlags_SpanFullWidth;

	ImGui::Text("Projects");    

		/* Set colums, items in table */
	if( ImGui::BeginTable("projects", 4, flags)){
		/* First column will use default _WidthStretch when ScrollX is
		 * off and _WidthFixed when ScrollX is on */
		ImGui::TableSetupColumn("Name",   	ImGuiTableColumnFlags_NoHide);
		ImGui::TableSetupColumn("Date",   	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
		ImGui::TableSetupColumn("Version",	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 12.0f);
		ImGui::TableSetupColumn("Author", 	ImGuiTableColumnFlags_WidthFixed, TEXT_BASE_WIDTH * 18.0f);
		ImGui::TableHeadersRow();


		if( nullptr != cache ){
			display_prj(cache);
		}
		ImGui::EndTable();
	}

}

static void prj_data_window(DataCache **cache){
	/* Show BOM/Information View */
	Prj **selected = cache_get_selected_prj(cache);
	ImGuiTabBarFlags tabbar_flags = ImGuiTabBarFlags_None;
	if( ImGui::BeginTabBar("Project Info", tabbar_flags ) ){
		if( ImGui::BeginTabItem("Info") ){
			//prj_info_tab( cache );
			ImGui::EndTabItem();
		}
	}

	free_prj(selected); 
}

static void display_prj(DataCache **cache){
	size_t nprjs = 0;
	uint64_t* toplevel_ipns;
	if ( cache_get_all_toplevel_prj_ipns(cache, &toplevel_ipns, &nprjs) ){
		for( size_t i = 0; i < nprjs; i++ ){
			display_prj_node(cache, toplevel_ipns[i]);
		}
	}
}

static void prj_info_tab(DataCache **cache){

	/* Get selected project */
	Prj **prj = cache_get_selected_prj(cache);
	char *pn;
	char *version;
	prj_get_pn(prj, &pn);
	prj_get_latest_version_name(prj, &version);

	/* Show information about project with selections for versions etc */
	ImGui::Text("Project Information Tab");
	ImGui::Separator();
	
	ImGui::Text("Project Part Number: %s", pn);

	/* Project Version */
	ImGui::Text("Project Version: %s", version);


}


static void prj_bom_tab( DataCache **cache ){
	
}

static void display_prj_node(DataCache **cache, uint64_t ipn){
	ImGuiTreeNodeFlags node_flags;

	ImGui::TableNextRow();
	ImGui::TableNextColumn();

	Prj **prj = cache_get_prj(cache, ipn);

	if( nullptr != prj) {
		char *latest_version;
		size_t vname_len = prj_get_latest_version_name(prj, &latest_version);
		bool is_selected = cache_is_selected_prj(cache, ipn);
		char *prjname;
		size_t prjname_len = prj_get_name(prj, &prjname);
		char *prj_pn;
		size_t prj_pn_len = prj_get_pn(prj, &prjname);
		// time_t time = prj_get_time_created(prj);
		time_t time = prj_get_time_mod(prj);
		char *author;
		size_t author_len = prj_get_version_author(prj, latest_version, &author);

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

			node_flags |= ImGuiTreeNodeFlags_OpenOnDoubleClick | \
									ImGuiTreeNodeFlags_SpanFullWidth;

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
			ImGui::Text(latest_version);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(author);

			/* Subproject pointer to use in loop */
			Prj **subprj = nullptr;
			if (open) {
				for( size_t i = 0; i < nsubprj; i++) {
					char *subprj_version;
					size_t subprjvers_len = prj_get_latest_version_name(subprj, &subprj_version);
					subprj = cache_get_prj(cache, sub_ipns[i] );
					/* Recurse into subsequent subproject */
					if( nullptr != subprj ){
						display_prj_node(cache, sub_ipns[i]);
					}
					/* Free the project, no longer needed */
					free_string(&subprj_version);
					free_prj(subprj);
				}
			}
			free_u64_vec(&sub_ipns, nsubprj);
		}
		else {
			/* No more subprojects, can simply display the info */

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
			ImGui::Text(latest_version);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(author);

		}

		/* cleanup */
		free_string(&author);
		free_string(&prjname);
		free_string(&latest_version);
		free_prj(prj);
	}
}