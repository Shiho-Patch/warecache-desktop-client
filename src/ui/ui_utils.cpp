#include <ui/ui_utils.h>
#include <imgui_internal.h>

void imgui_LockTableLayoutWithMinColumnWidth(const int min_column_width) {
    ImGuiTable* table = ImGui::GetCurrentTable();
    assert(table && !table->IsLayoutLocked);
    ImGui::PushStyleVarX(ImGuiStyleVar_FramePadding, min_column_width);
    ImGui::TableUpdateLayout(table);
    ImGui::PopStyleVar();
    assert(table->MinColumnWidth == min_column_width);
    table->IsLayoutLocked = true;
};
