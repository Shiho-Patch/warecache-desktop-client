#ifndef UI_BOMS_H
#define UI_BOMS_H

#include <wc-api/wc-api-cpp.h>

void prj_search_dropdown(DataCache** cache, Prj*** selection);
void new_bom_window(bool *show, DataCache **cache);
void edit_bom_window(bool *show, DataCache **cache);

uint64_t new_bom_window_with_prj(bool* show_window, DataCache** cache, Prj** prj);

#endif /* UI_BOMS_H */
