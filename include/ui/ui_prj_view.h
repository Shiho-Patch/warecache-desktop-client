/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_PROJVIEW_H
#define UI_PROJVIEW_H

#include <imgui.h>
#include <wc-api/wc-api-cpp.h>

void show_prj_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions);

#endif /* UI_PROJVIEW_H */
