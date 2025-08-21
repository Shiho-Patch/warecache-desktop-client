/*
 * 	SPDX-FileCopyrightText: 2025 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_INVVIEW_H
#define UI_INVVIEW_H

#include <imgui.h>
#include <wc-api/wc-api-cpp.h>

void show_inv_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions);

#endif /* UI_INVVIEW_H */
