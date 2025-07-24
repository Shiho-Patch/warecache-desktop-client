
#include <ui/ui_import.h>
#include <L2DFileDialog.h>

void import_part_window(bool *show, DataCache **cache){
	static char filepath [1024] = {'\0'};
	static char* file_dialog_buffer = nullptr;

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
			file_dialog_buffer = filepath;
			FileDialog::file_dialog_open = true; /* Need this to start the dialog */
			FileDialog::file_dialog_open_type = FileDialog::FileDialogType::OpenFile;
		}

		/* Filepath picker */
		if( FileDialog::file_dialog_open ){
			FileDialog::ShowFileDialog( &FileDialog::file_dialog_open, file_dialog_buffer, sizeof( file_dialog_buffer ), FileDialog::FileDialogType::OpenFile);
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
	static char* file_dialog_buffer = nullptr;

	static char bom_name[256] = {'\0'};
	static char bom_version[256] = {'\0'};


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

		ImGui::InputText("File Path", filepath, sizeof( filepath ));
		ImGui::SameLine();

		/* Button to open filepicker dialog */
		if( ImGui::Button("Browse##import_filepath") ){
			file_dialog_buffer = filepath;
			FileDialog::file_dialog_open = true; /* Need this to start the dialog */
			FileDialog::file_dialog_open_type = FileDialog::FileDialogType::OpenFile;
		}

		/* Filepath picker */
		if( FileDialog::file_dialog_open ){
			FileDialog::ShowFileDialog( &FileDialog::file_dialog_open, file_dialog_buffer, sizeof( file_dialog_buffer ), FileDialog::FileDialogType::OpenFile);
		}


		/* Button to start import */
		if( ImGui::Button("Import") ) {
			y_log_message(Y_LOG_LEVEL_DEBUG, "Path received: %s", filepath);
			bom_ipn = import_bom_csv(cache, bom_name, bom_version, filepath);
			if ( bom_ipn != 0 ){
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

	return bom_ipn;
}

