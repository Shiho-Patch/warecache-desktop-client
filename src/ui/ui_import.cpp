
#include <ui/ui_import.h>
#include <ui/ui_boms.h>
#include <nfd.h>

void import_part_window(bool *show, DataCache **cache){
	static char filepath [1024] = {'\0'};
	static nfdu8char_t* file_dialog_buffer = nullptr;

	static char ptype_selection[256] = {'\0'};

	/* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

	ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;


	if( ImGui::Begin("Import Parts", show, flags) ) {

		ImGui::Text("Select parts file to import");
		ImGui::Separator();

		ImGui::InputText("Part Type", ptype_selection, sizeof( ptype_selection ));

		ImGui::InputText("File Path", filepath, sizeof( filepath ));
		ImGui::SameLine();

		/* Button to open filepicker dialog */
		if( ImGui::Button("Browse##import_filepath") ){
			nfdu8filteritem_t filters[1] = {{"CSV", "csv"}};
			nfdresult_t result = NFD_OpenDialog(&file_dialog_buffer, filters, 2, nullptr);
			if( result == NFD_OKAY) {
				strncpy(filepath, file_dialog_buffer, (sizeof(filepath) / sizeof(char)) - 1);
				y_log_message(Y_LOG_LEVEL_INFO, "New file to import: %s", filepath);
				NFD_FreePathU8(file_dialog_buffer);
			}
			else if(result == NFD_CANCEL) {
				y_log_message(Y_LOG_LEVEL_DEBUG, "File selection cancelled");
			}
			else {
				y_log_message(Y_LOG_LEVEL_ERROR, "File dialog error: %s", NFD_GetError());
			}

		}

		/* Button to start import */
		if( ImGui::Button("Import") ) {
			y_log_message(Y_LOG_LEVEL_DEBUG, "Path received: %s", filepath);
			if (import_part_csv(cache, ptype_selection, filepath) ){
				y_log_message(Y_LOG_LEVEL_INFO, "Imported parts file succesfully: %s", filepath);
			}
			else {
				y_log_message(Y_LOG_LEVEL_ERROR, "Imported parts file failed: %s", filepath);
			}
			*show = false;
		}

		ImGui::SameLine();
		if( ImGui::Button("Cancel") ){
			/* Cleanup and exit window */
			*show = false;
		}

		ImGui::End();
	}
}

uint64_t import_bom_window(bool *show, DataCache **cache){
	static char filepath [1024] = {'\0'};
	static nfdu8char_t* file_dialog_buffer = nullptr;

	static char bom_name[256] = {'\0'};
	static char bom_version[256] = {'\0'};
	static Prj** prj = nullptr;


	/* Ensure popup is in the center */
	ImVec2 center = ImGui::GetMainViewport()->GetCenter();
	ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2( 0.5f, 0.5f));

	ImGuiWindowFlags flags =   ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoCollapse \
							 | ImGuiWindowFlags_NoSavedSettings;

	uint64_t bom_ipn = 0;

	if( ImGui::Begin("Import Parts", show, flags) ) {

		ImGui::Text("Select parts file to import");
		ImGui::Separator();

		ImGui::InputText("Bom Name", bom_name, sizeof( bom_name ));
		ImGui::InputText("Bom Version", bom_version, sizeof( bom_version ));
		prj_search_dropdown(cache, &prj);

		ImGui::InputText("File Path", filepath, sizeof( filepath ));
		ImGui::SameLine();

		/* Button to open filepicker dialog */
		if( ImGui::Button("Browse##import_filepath") ){
			nfdu8filteritem_t filters[1] = {{"CSV", "csv"}};
			nfdresult_t result = NFD_OpenDialog(&file_dialog_buffer, filters, 2, nullptr);
			if( result == NFD_OKAY) {
				strncpy(filepath, file_dialog_buffer, (sizeof(filepath) / sizeof(char)) - 1);
				y_log_message(Y_LOG_LEVEL_INFO, "New file to import: %s", filepath);
				NFD_FreePathU8(file_dialog_buffer);
			}
			else if(result == NFD_CANCEL) {
				y_log_message(Y_LOG_LEVEL_DEBUG, "File selection cancelled");
			}
			else {
				y_log_message(Y_LOG_LEVEL_ERROR, "File dialog error: %s", NFD_GetError());
			}
		}



		/* Button to start import */
		if( ImGui::Button("Import") ) {
			y_log_message(Y_LOG_LEVEL_DEBUG, "Path received: %s", filepath);
			int32_t project_ipn = (prj != nullptr) ? (int32_t)prj_get_ipn(prj) : 0;
			bom_ipn = import_bom_csv(cache, bom_name, bom_version, filepath, project_ipn);
			if ( bom_ipn != 0 ){
				y_log_message(Y_LOG_LEVEL_INFO, "Imported bom file succesfully: %s", filepath);
			}
			else {
				y_log_message(Y_LOG_LEVEL_ERROR, "Imported bom file failed: %s", filepath);
			}
			*show = false;
		}

		ImGui::SameLine();
		if( ImGui::Button("Cancel") ){
			/* Cleanup and exit window */
			*show = false;
		}

		ImGui::End();
	}

	return bom_ipn;
}

