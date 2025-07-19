/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_PRJS_H
#define UI_PRJS_H

#include <cstring>
#include <ctype.h>
#include <imgui.h>
#include <iterator>
#include <misc/cpp/imgui_stdlib.h>
#include <mutex>
#include <string>
#include <vector>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

void new_prj_window(bool *show, DataCache **cache);
void new_prjversion_window(bool* show, DataCache** cache, Prj** prj);

// void new_subprj_window(bool *show, DataCache **cache, Prj **prj);

// void edit_prj_window(bool *show, DataCache **cache);


#endif /* UI_PRJS_H */
