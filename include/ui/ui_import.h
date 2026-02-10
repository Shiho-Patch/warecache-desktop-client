#ifndef UI_IMPORT_H
#define UI_IMPORT_H

#include <imgui.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

void import_part_window(bool *show, DataCache **cache);
uint64_t import_bom_window(bool *show, DataCache **cache, Prj** prj = nullptr);

#endif /* UI_IMPORT_H */
