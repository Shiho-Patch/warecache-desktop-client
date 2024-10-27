/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_PARTS_H
#define UI_PARTS_H

#include <cstring>
#include <ctype.h>
#include <db_handle.h>
#include <imgui.h>
#include <iterator>
#include <misc/cpp/imgui_stdlib.h>
#include <mutex>
#include <string>
#include <vector>
#include <yder.h>

void new_part_window(bool *show, struct dbinfo_t **info);
void edit_part_window(bool *show, struct part_t *part_in,
                      struct dbinfo_t **info);

#endif /* UI_PARTS_H */
