/*
 * 	SPDX-FileCopyrightText: 2024 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_MAIN_H
#define UI_MAIN_H

#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <time.h>
#include <vector>
#include <yder.h>
#include <ui/ui_view_settings.h>
#include <wc-api/wc-api-cpp.h>
#include <settings/settings.h>

bool root_view(DataCache*** cache, WCSettings* settings, struct fonts_t fonts, bool db_connected);

#endif /* UI_MAIN_H */
