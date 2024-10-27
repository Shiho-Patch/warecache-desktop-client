/*
 * 	SPDX-FileCopyrightText: 2022 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_PROJVIEW_H
#define UI_PROJVIEW_H

#include <db_handle.h>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>
#include <prj_cache.h>
#include <prj_funct.h>
#include <prjcache.h>
#include <time.h>
#include <vector>
#include <yder.h>

void show_project_view(int *db_stat, struct dbinfo_t **info,
                       bool show_all_projects, class Prjcache *cache,
                       ImGuiTableFlags table_flags);
void partinfo_window(struct dbinfo_t **info, struct part_t *selected_item);

#endif /* UI_PROJVIEW_H */
