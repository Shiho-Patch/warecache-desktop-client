#ifndef UI_BOMS_H
#define UI_BOMS_H

#endif /* UI_BOMS_H */
#include <wc-api/wc-api-cpp.h>

void new_bom_window(bool *show, DataCache **cache);
void edit_bom_window(bool *show, DataCache **cache);

uint64_t new_bom_window_with_prj(bool* show_window, DataCache** cache, Prj** prj);
