/*
 * 	SPDX-FileCopyrightText: 2025 Slant Tech, Dylan Wadler
 * <dwadler@slant.tech>
 *
 * 	SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef UI_INVSENSOR_H
#define UI_INVSENSOR_H

#include <imgui.h>
#include <wc-api/wc-api-cpp.h>

std::string formatTimeDuration(time_t duration);

void drawSensorWidget(const char *name, DataCache **cache, Sensor **sensor, ImVec2 size = ImVec2(300, 150));
#endif /* UI_INVSENSOR_H */
