/*
 * 	SPDX-FileCopyrightText: 2024 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_PARTS_H
#define UI_PARTS_H

#include <cstring>
#include <ctype.h>
#include <imgui.h>
#include <iterator>
#include <misc/cpp/imgui_stdlib.h>
#include <mutex>
#include <string>
#include <vector>
#include <yder.h>
#include <wc-api/wc-api-cpp.h>

void new_part_window(bool *show, DataCache** cache);
void edit_part_window(bool *show, DataCache **cache);

#endif /* UI_PARTS_H */
