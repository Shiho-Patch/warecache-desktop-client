#include <imgui_internal.h>
#include <ui/ui_utils.h>

void imgui_LockTableLayoutWithMinColumnWidth(const int min_column_width) {
	ImGuiTable* table = ImGui::GetCurrentTable();
	assert(table && !table->IsLayoutLocked);
	ImGui::PushStyleVarX(ImGuiStyleVar_FramePadding, min_column_width);
	ImGui::TableUpdateLayout(table);
	ImGui::PopStyleVar();
	assert(table->MinColumnWidth == min_column_width);
	table->IsLayoutLocked = true;
};

void imgui_set_center_text(char* label, float alignment) {
	ImGuiStyle& style = ImGui::GetStyle();

	float size  = ImGui::CalcTextSize(label).x + style.FramePadding.x * 2.0f;
	float avail = ImGui::GetContentRegionAvail().x;

	float off = (avail - size) * alignment;
	if ( off > 0.0f ) {
		ImGui::SetCursorPosX(ImGui::GetCursorPosX() + off);
	}
}