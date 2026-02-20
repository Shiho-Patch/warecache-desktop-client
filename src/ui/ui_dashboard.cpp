#include <ui/ui_dashboard_view.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <map>
#include <algorithm>

static const char *lifecycle_labels[] = {
	"Unknown",
	"Production",
	"NRND",
	"Last Time Buy",
	"Obsolete"
};

/* ── BOM usage tracking for "Most Used Parts" ─────────────── */
struct BomUsageEntry {
	std::string ptype;
	uint64_t    ipn;
	uint64_t    total_qty;
	int         project_count;
};

/* ── Forward declarations ─────────────────────────────────── */
static void draw_kpi_boxes(DataCache** cache);
static void draw_charts(DataCache** cache);
static void draw_alerts(DataCache** cache);
static void draw_data_tables(DataCache** cache);
static void draw_latest_produced(DataCache** cache);

/* ── Main entry point ─────────────────────────────────────── */
void show_dashboard_view(DataCache** cache, WCSettings* settings, ImVec2 dimensions) {
	if (cache == nullptr) return;

	ImGui::BeginChild("##dashboard_scroll", dimensions, 0, ImGuiWindowFlags_None);

	ImGui::SeparatorText("Dashboard");

	draw_kpi_boxes(cache);
	ImGui::Spacing();
	draw_charts(cache);
	ImGui::Spacing();
	draw_alerts(cache);
	ImGui::Spacing();
	draw_data_tables(cache);
	ImGui::Spacing();
	draw_latest_produced(cache);

	ImGui::EndChild();
}

/* ── Row 1: KPI Stat Boxes ────────────────────────────────── */
static void draw_kpi_boxes(DataCache** cache) {

	/* Count open orders and build 90-day area chart */
	ProductionOrder*** orders = nullptr;
	size_t norders = cache_get_all_orders(cache, &orders);
	int open_count = 0;

	/* Compute open order count at end of each of the last 90 days */
	float sparkline[90] = {0};
	float spark_xs[90] = {0};
	time_t now = time(NULL);

	/* Build date labels and x values for ticks */
	const int num_ticks = 6;
	double tick_positions[num_ticks];
	char tick_label_bufs[num_ticks][16];
	const char* tick_labels[num_ticks];
	for (int t = 0; t < num_ticks; t++) {
		int d = t * 89 / (num_ticks - 1);  /* evenly spaced day indices */
		tick_positions[t] = (double)d;
		time_t day_time = now - (time_t)(89 - d) * 86400;
		struct tm* lt = localtime(&day_time);
		strftime(tick_label_bufs[t], sizeof(tick_label_bufs[t]), "%b %d", lt);
		tick_labels[t] = tick_label_bufs[t];
	}

	for (size_t i = 0; i < norders; i++) {
		if (orders[i] == nullptr) continue;
		int32_t st = production_order_get_status(orders[i]);
		if (st <= 3) open_count++;

		uint64_t created = production_order_get_time_created(orders[i]);
		uint64_t completed = production_order_get_time_completed(orders[i]);

		for (int d = 0; d < 90; d++) {
			/* End of day: d=0 is 89 days ago, d=89 is today */
			time_t day_end = now - (time_t)(89 - d) * 86400;
			if ((time_t)created > day_end) continue;
			/* Was it still open at day_end? */
			if (completed == 0 || (time_t)completed > day_end) {
				sparkline[d]++;
			}
		}
	}
	if (norders > 0) {
		free_production_order_vec(orders, norders);
	}
	for (int d = 0; d < 90; d++) spark_xs[d] = (float)d;

	size_t num_containers = cache_get_num_container(cache);
	size_t num_sensors    = cache_get_num_sensor(cache);

	float box_width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2) / 3.0f;
	float box_height = ImGui::GetFontSize() * 6.0f;

	/* Open Orders box */
	ImGui::BeginChild("##kpi_orders", ImVec2(box_width, box_height), ImGuiChildFlags_Borders);
	ImGui::Text("Open Orders");
	ImGui::SetWindowFontScale(2.0f);
	ImGui::Text("%d", open_count);
	ImGui::SetWindowFontScale(1.0f);
	ImGui::SameLine();
	{
		float chart_width = ImGui::GetContentRegionAvail().x;
		float chart_height = ImGui::GetContentRegionAvail().y;//ImGui::GetFontSize() * 2.0f;
		if (ImChart::BeginChart("##orders_area", ImVec2(chart_width, chart_height),
				ImChartFlags_Minimal | ImChartFlags_NoAnimate)) {
			ImChart::SetupAxisTicksX(tick_positions, tick_labels, num_ticks);
			ImChart::SetupAxisScaleY(ImChartScale_Linear, ImChartAxisFlags_Integer);
			ImChart::PlotArea("##open_orders", spark_xs, sparkline, 90,
					ImChartAreaFlags_NoSmooth | ImChartAreaFlags_NoMarkers);
			ImChart::EndChart();
		}
	}
	ImGui::EndChild();

	ImGui::SameLine();

	/* Containers box */
	ImGui::BeginChild("##kpi_containers", ImVec2(box_width, box_height), ImGuiChildFlags_Borders);
	ImGui::Text("Containers");
	ImGui::SetWindowFontScale(2.0f);
	ImGui::Text("%zu", num_containers);
	ImGui::SetWindowFontScale(1.0f);
	ImGui::EndChild();

	ImGui::SameLine();

	/* Sensors box */
	ImGui::BeginChild("##kpi_sensors", ImVec2(box_width, box_height), ImGuiChildFlags_Borders);
	ImGui::Text("Sensors");
	ImGui::SetWindowFontScale(2.0f);
	ImGui::Text("%zu", num_sensors);
	ImGui::SetWindowFontScale(1.0f);
	ImGui::EndChild();
}

/* ── Row 2: Charts ────────────────────────────────────────── */
static void draw_charts(DataCache** cache) {

	ImGuiTableColumnFlags col_flags = ImGuiTableColumnFlags_NoHide
									| ImGuiTableColumnFlags_NoClip
									| ImGuiTableColumnFlags_NoSort
									| ImGuiTableColumnFlags_NoResize
									| ImGuiTableColumnFlags_NoReorder;

	if (ImGui::BeginTable("##dashboard_charts", 2)) {
		ImGui::TableSetupColumn("Order Status", col_flags);
		ImGui::TableSetupColumn("Part Lifecycle", col_flags);
		ImGui::TableHeadersRow();
		ImGui::TableNextRow();

		/* ── Left: Order Status Distribution ──────────── */
		ImGui::TableNextColumn();
		{
			ProductionOrder*** orders = nullptr;
			size_t norders = cache_get_all_orders(cache, &orders);

			double status_counts[6] = {0};
			const char* status_names[6] = {"Draft", "Pending", "Confirmed", "In Progress", "Completed", "Cancelled"};

			for (size_t i = 0; i < norders; i++) {
				if (orders[i] == nullptr) continue;
				int32_t st = production_order_get_status(orders[i]);
				if (st >= 0 && st < 6) status_counts[st]++;
			}
			if (norders > 0) {
				free_production_order_vec(orders, norders);
			}

			float chart_width = ImGui::GetContentRegionAvail().x;
			if (ImChart::BeginChart("##order_status_pie", ImVec2(chart_width, 300),
					ImChartFlags_NoAxes | ImChartFlags_NoGrid)) {
				ImChart::SetupLegend(ImChartLocation_West, ImChartLegendFlags_Outside);
				ImChart::PlotPie(status_names, status_counts, 6, 0.5, 0.5, 0.4, ImChartPieFlags_NoLabels);
				ImChart::EndChart();
			}
		}

		/* ── Right: Part Lifecycle Distribution ────────── */
		ImGui::TableNextColumn();
		{
			double lifecycle_counts[(uint64_t)Lifecycle::MaxStatus] = {0};

			char** ptypes;
			size_t nptypes = cache_get_part_type_names(cache, &ptypes);

			for (size_t t = 0; t < nptypes; t++) {
				for (uint64_t lc = 0; lc < (uint64_t)Lifecycle::MaxStatus; lc++) {
					int64_t cnt = get_ptype_parts_lifecycle(cache, ptypes[t], nullptr, (Lifecycle)lc);
					lifecycle_counts[lc] += (double)cnt;
				}
			}
			if (nptypes > 0) {
				free_string_vec(ptypes, nptypes);
			}

			float chart_width = ImGui::GetContentRegionAvail().x;
			if (ImChart::BeginChart("##lifecycle_pie", ImVec2(chart_width, 300),
					ImChartFlags_NoAxes | ImChartFlags_NoGrid)) {
				ImChart::SetupLegend(ImChartLocation_West, ImChartLegendFlags_Outside);
				ImChart::PlotPie(lifecycle_labels, lifecycle_counts, (int)Lifecycle::MaxStatus,
						0.5, 0.5, 0.4, ImChartPieFlags_NoLabels);
				ImChart::EndChart();
			}
		}

		ImGui::EndTable();
	}
}

/* ── Row 3: Alerts & Warnings ─────────────────────────────── */
static void draw_alerts(DataCache** cache) {

	if (ImGui::CollapsingHeader("Alerts & Warnings", ImGuiTreeNodeFlags_DefaultOpen)) {

		bool has_alerts = false;

		/* ── Stale sensors ────────────────────────────── */
		Sensor** sensors = nullptr;
		size_t nsensors = cache_get_all_sensors(cache, &sensors);
		time_t now = time(NULL);

		struct StaleSensorInfo {
			std::string serial;
			std::string part_type;
			time_t      last_updated;
			time_t      staleness;
		};
		std::vector<StaleSensorInfo> stale_sensors;

		for (size_t i = 0; i < nsensors; i++) {
			if (sensors[i] == nullptr) continue;
			if (!sensor_check_registered(&sensors[i])) continue;

			int64_t last = sensor_get_last_updated(&sensors[i]);
			time_t staleness = (last == 0) ? now : (now - (time_t)last);

			if (staleness > 86400) { /* > 24 hours */
				StaleSensorInfo info;
				char** sn = sensor_get_serial(&sensors[i]);
				if (sn) {
					info.serial = *sn;
					free_string(sn);
				}
				char** pt = sensor_get_part_type(&sensors[i]);
				if (pt && *pt) {
					info.part_type = *pt;
					free_string(pt);
				}
				info.last_updated = (time_t)last;
				info.staleness = staleness;
				stale_sensors.push_back(info);
			}
		}
		if (nsensors > 0) {
			free_sensor_vec(sensors, nsensors);
		}

		if (!stale_sensors.empty()) {
			has_alerts = true;
			ImGui::Text("Stale Sensors (%zu):", stale_sensors.size());
			ImGui::Indent();
			for (auto& s : stale_sensors) {
				ImVec4 color = ImVec4(1.0f, 0.8f, 0.0f, 1.0f);  /* yellow: > 24h */

				std::string time_str = (s.last_updated == 0)
					? "Never"
					: formatTimeDuration(s.staleness) + " ago";

				ImGui::TextColored(color, "%s", s.serial.c_str());
				ImGui::SameLine();
				ImGui::Text("| %s | Last seen: %s",
						s.part_type.empty() ? "Unassigned" : s.part_type.c_str(),
						time_str.c_str());
			}
			ImGui::Unindent();
		}

		/* ── EOL parts warning ────────────────────────── */
		char** ptypes;
		size_t nptypes = cache_get_part_type_names(cache, &ptypes);
		int eol_count = 0;
		for (size_t t = 0; t < nptypes; t++) {
			eol_count += (int)get_ptype_parts_lifecycle(cache, ptypes[t], nullptr, Lifecycle::Nrnd);
			eol_count += (int)get_ptype_parts_lifecycle(cache, ptypes[t], nullptr, Lifecycle::LastTimeBuy);
			eol_count += (int)get_ptype_parts_lifecycle(cache, ptypes[t], nullptr, Lifecycle::Obsolete);
		}
		if (nptypes > 0) {
			free_string_vec(ptypes, nptypes);
		}

		if (eol_count > 0) {
			has_alerts = true;
			ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f),
					"%d part(s) at end-of-life (NRND/Last Time Buy/Obsolete)", eol_count);
		}

		if (!has_alerts) {
			ImGui::TextDisabled("No alerts at this time.");
		}
	}
}

/* ── Row 4: Data Tables ───────────────────────────────────── */
static void draw_data_tables(DataCache** cache) {

	ImGuiTableColumnFlags col_flags = ImGuiTableColumnFlags_NoHide
									| ImGuiTableColumnFlags_NoClip
									| ImGuiTableColumnFlags_NoSort
									| ImGuiTableColumnFlags_NoResize
									| ImGuiTableColumnFlags_NoReorder;

	if (ImGui::BeginTable("##dashboard_tables", 2)) {
		ImGui::TableSetupColumn("Low Stock Parts", col_flags);
		ImGui::TableSetupColumn("Most Used Parts", col_flags);
		ImGui::TableHeadersRow();
		ImGui::TableNextRow();

		/* ── Left: Low Stock Parts ────────────────────── */
		ImGui::TableNextColumn();
		{
			static int threshold = 10;

			struct LowStockItem {
				std::string ptype;
				std::string mpn;
				std::string mfg;
				uint64_t    qty;
			};
			std::vector<LowStockItem> low_items;

			char** ptypes;
			size_t nptypes = cache_get_part_type_names(cache, &ptypes);
			for (size_t t = 0; t < nptypes; t++) {
				Part*** parts = nullptr;
				size_t nparts = cache_ptype_get_all_parts(cache, ptypes[t], &parts);
				for (size_t i = 0; i < nparts; i++) {
					if (parts[i] == nullptr) continue;
					uint64_t ipn = part_get_ipn(parts[i]);

					/* Skip project assembly types */
					if (part_get_prj_ipn(parts[i]) >= 0) continue;

					char** mpn_ptr = part_get_mpn(parts[i]);

					uint64_t qty = 0;
					bool has_sensor = cache_get_part_all_sensor_quantity(cache, ptypes[t], ipn, &qty);

					/* Skip parts with 0 qty that have no sensor tracking */
					if (qty == 0 && !has_sensor) {
						if (mpn_ptr) free_string(mpn_ptr);
						continue;
					}

					if ((int64_t)qty < threshold) {
						LowStockItem item;
						item.ptype = ptypes[t];
						if (mpn_ptr && *mpn_ptr) {
							item.mpn = *mpn_ptr;
						}
						char** mfg_ptr = part_get_mfg(parts[i]);
						if (mfg_ptr && *mfg_ptr) {
							item.mfg = *mfg_ptr;
							free_string(mfg_ptr);
						}
						item.qty = qty;
						low_items.push_back(item);
					}
					if (mpn_ptr) free_string(mpn_ptr);
				}
				if (nparts > 0) {
					free_part_vec(parts, nparts);
				}
			}
			if (nptypes > 0) {
				free_string_vec(ptypes, nptypes);
			}

			/* Sort by qty ascending */
			std::sort(low_items.begin(), low_items.end(),
					[](const LowStockItem& a, const LowStockItem& b) { return a.qty < b.qty; });

			static const ImGuiTableFlags table_flags =
				ImGuiTableFlags_SizingStretchProp |
				ImGuiTableFlags_BordersOuter |
				ImGuiTableFlags_BordersV |
				ImGuiTableFlags_RowBg |
				ImGuiTableFlags_ScrollY;

			if (ImGui::BeginTable("LowStockDash", 4, table_flags, ImVec2(0, 300))) {
				ImGui::TableSetupColumn("Part Type", ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("MPN",       ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("Mfg",       ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("Stock",     ImGuiTableColumnFlags_WidthFixed, 60);
				ImGui::TableHeadersRow();

				for (auto& item : low_items) {
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%s", item.ptype.c_str());
					ImGui::TableSetColumnIndex(1);
					ImGui::Text("%s", item.mpn.c_str());
					ImGui::TableSetColumnIndex(2);
					ImGui::Text("%s", item.mfg.c_str());
					ImGui::TableSetColumnIndex(3);
					if (item.qty == 0)
						ImGui::TextColored(ImVec4(1.0f, 0.3f, 0.3f, 1.0f), "%lu", item.qty);
					else
						ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "%lu", item.qty);
				}

				ImGui::EndTable();
			}
			ImGui::SetNextItemWidth(100);
			ImGui::InputInt("Threshold##low_stock", &threshold);
			if (threshold < 0) threshold = 0;
		}

		/* ── Right: Most Used Parts ───────────────────── */
		ImGui::TableNextColumn();
		{

			/* Throttle: recompute every 300 frames (~5s at 60fps) */
			static int frame_counter = 0;
			static std::vector<BomUsageEntry> usage_list;

			if (frame_counter++ % 300 == 0) {
				std::map<std::string, BomUsageEntry> usage_map;

				Prj*** prjs = nullptr;
				size_t nprjs = cache_get_all_toplevel_prj(cache, &prjs);

				for (size_t p = 0; p < nprjs; p++) {
					if (prjs[p] == nullptr) continue;

					/* Get latest version */
					char* latest = nullptr;
					prj_get_latest_version_name(prjs[p], &latest);
					if (latest == nullptr) continue;

					/* Get all recursively aggregated items for this project version */
					Item*** items = nullptr;
					size_t nitems = get_all_parts_for_prjver(cache, prjs[p], latest, &items);

					for (size_t j = 0; j < nitems; j++) {
						if (items[j] == nullptr) continue;

						char** item_ptype = bom_item_get_ptype(items[j]);
						uint64_t item_ipn = bom_item_get_ipn(items[j]);
						uint64_t item_qty = bom_item_get_q(items[j]);

						if (item_ptype && *item_ptype) {
							std::string key = std::string(*item_ptype) + ":" + std::to_string(item_ipn);
							auto it = usage_map.find(key);
							if (it != usage_map.end()) {
								it->second.total_qty += item_qty;
								it->second.project_count++;
							} else {
								BomUsageEntry entry;
								entry.ptype = *item_ptype;
								entry.ipn = item_ipn;
								entry.total_qty = item_qty;
								entry.project_count = 1;
								usage_map[key] = entry;
							}
							free_string(item_ptype);
						}
					}
					if (nitems > 0) {
						free_item_vec(items, nitems);
					}

					free_string(&latest);
				}
				if (nprjs > 0) {
					cache_free_toplevel_prj_vec(prjs, nprjs);
				}

				/* Convert map to vector and sort */
				usage_list.clear();
				for (auto& kv : usage_map) {
					usage_list.push_back(kv.second);
				}
				std::sort(usage_list.begin(), usage_list.end(),
						[](const BomUsageEntry& a, const BomUsageEntry& b) {
							return a.total_qty > b.total_qty;
						});
			}

			static const ImGuiTableFlags table_flags =
				ImGuiTableFlags_SizingStretchProp |
				ImGuiTableFlags_BordersOuter |
				ImGuiTableFlags_BordersV |
				ImGuiTableFlags_RowBg |
				ImGuiTableFlags_ScrollY;

			if (ImGui::BeginTable("MostUsedDash", 5, table_flags, ImVec2(0, 300))) {
				ImGui::TableSetupColumn("Part Type", ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("MPN",       ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("Mfg",       ImGuiTableColumnFlags_NoHide);
				ImGui::TableSetupColumn("Total Qty", ImGuiTableColumnFlags_WidthFixed, 70);
				ImGui::TableSetupColumn("# Prjs",    ImGuiTableColumnFlags_WidthFixed, 50);
				ImGui::TableHeadersRow();

				size_t show_count = (usage_list.size() > 20) ? 20 : usage_list.size();
				for (size_t i = 0; i < show_count; i++) {
					auto& entry = usage_list[i];

					/* Resolve part for MPN/Mfg display */
					Part** part = cache_get_part(cache, entry.ptype.c_str(), entry.ipn);

					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::Text("%s", entry.ptype.c_str());

					ImGui::TableSetColumnIndex(1);
					if (part) {
						char** mpn = part_get_mpn(part);
						ImGui::Text("%s", (mpn && *mpn) ? *mpn : "-");
						if (mpn) free_string(mpn);
					} else {
						ImGui::Text("-");
					}

					ImGui::TableSetColumnIndex(2);
					if (part) {
						char** mfg = part_get_mfg(part);
						ImGui::Text("%s", (mfg && *mfg) ? *mfg : "-");
						if (mfg) free_string(mfg);
					} else {
						ImGui::Text("-");
					}

					ImGui::TableSetColumnIndex(3);
					ImGui::Text("%lu", entry.total_qty);

					ImGui::TableSetColumnIndex(4);
					ImGui::Text("%d", entry.project_count);

					if (part) free_part(part);
				}

				ImGui::EndTable();
			}
		}

		ImGui::EndTable();
	}
}

/* ── Row 5: Latest Produced Projects ──────────────────────── */
static void draw_latest_produced(DataCache** cache) {

	ProducedProject*** produced = nullptr;
	size_t nproduced = cache_get_all_produced(cache, &produced);

	if (nproduced == 0 || produced == nullptr) {
		ImGui::SeparatorText("Pending Production");
		ImGui::TextDisabled("No produced projects recorded.");
		ImGui::SeparatorText("Latest Completed");
		ImGui::TextDisabled("No produced projects recorded.");
		return;
	}

	/* Split into pending (time_completed == 0) and completed */
	std::vector<size_t> pending_idx;
	std::vector<size_t> completed_idx;
	for (size_t i = 0; i < nproduced; i++) {
		if (produced[i] == nullptr) continue;
		uint64_t tc = produced_project_get_time_completed(produced[i]);
		if (tc == 0)
			pending_idx.push_back(i);
		else
			completed_idx.push_back(i);
	}

	/* Sort completed by time descending */
	std::sort(completed_idx.begin(), completed_idx.end(), [&](size_t a, size_t b) {
		return produced_project_get_time_completed(produced[a])
			 > produced_project_get_time_completed(produced[b]);
	});

	static const ImGuiTableFlags table_flags =
		ImGuiTableFlags_SizingStretchProp |
		ImGuiTableFlags_BordersOuter |
		ImGuiTableFlags_BordersV |
		ImGuiTableFlags_RowBg |
		ImGuiTableFlags_ScrollY;

	/* ── Pending Production ──────────────────────── */
	ImGui::SeparatorText("Pending Production");
	if (pending_idx.empty()) {
		ImGui::TextDisabled("No pending items.");
	} else if (ImGui::BeginTable("PendingProduced", 4, table_flags, ImVec2(0, 200))) {
		ImGui::TableSetupColumn("Serial #",    ImGuiTableColumnFlags_WidthFixed, 60);
		ImGui::TableSetupColumn("Project MPN", ImGuiTableColumnFlags_NoHide);
		ImGui::TableSetupColumn("Version",     ImGuiTableColumnFlags_WidthFixed, 80);
		ImGui::TableSetupColumn("Order ID",    ImGuiTableColumnFlags_WidthFixed, 60);
		ImGui::TableHeadersRow();

		for (auto idx : pending_idx) {
			ProducedProject** pp = produced[idx];

			int32_t serial   = produced_project_get_serial_number(pp);
			int32_t order_id = produced_project_get_order_id(pp);
			char** mpn_ptr = produced_project_get_project_mpn(pp);
			char** ver_ptr = produced_project_get_project_version(pp);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("%d", serial);
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("%s", (mpn_ptr && *mpn_ptr) ? *mpn_ptr : "-");
			ImGui::TableSetColumnIndex(2);
			ImGui::Text("%s", (ver_ptr && *ver_ptr) ? *ver_ptr : "-");
			ImGui::TableSetColumnIndex(3);
			ImGui::Text("%d", order_id);

			if (mpn_ptr) free_string(mpn_ptr);
			if (ver_ptr) free_string(ver_ptr);
		}
		ImGui::EndTable();
	}

	ImGui::Spacing();

	/* ── Latest Completed ────────────────────────── */
	ImGui::SeparatorText("Latest Completed");
	if (completed_idx.empty()) {
		ImGui::TextDisabled("No completed items.");
	} else if (ImGui::BeginTable("CompletedProduced", 5, table_flags, ImVec2(0, 250))) {
		ImGui::TableSetupColumn("Serial #",    ImGuiTableColumnFlags_WidthFixed, 60);
		ImGui::TableSetupColumn("Project MPN", ImGuiTableColumnFlags_NoHide);
		ImGui::TableSetupColumn("Version",     ImGuiTableColumnFlags_WidthFixed, 80);
		ImGui::TableSetupColumn("Order ID",    ImGuiTableColumnFlags_WidthFixed, 60);
		ImGui::TableSetupColumn("Completed",   ImGuiTableColumnFlags_NoHide);
		ImGui::TableHeadersRow();

		size_t show_count = (completed_idx.size() > 10) ? 10 : completed_idx.size();
		for (size_t n = 0; n < show_count; n++) {
			ProducedProject** pp = produced[completed_idx[n]];

			int32_t serial   = produced_project_get_serial_number(pp);
			int32_t order_id = produced_project_get_order_id(pp);
			uint64_t tc      = produced_project_get_time_completed(pp);
			char** mpn_ptr = produced_project_get_project_mpn(pp);
			char** ver_ptr = produced_project_get_project_version(pp);

			ImGui::TableNextRow();
			ImGui::TableSetColumnIndex(0);
			ImGui::Text("%d", serial);
			ImGui::TableSetColumnIndex(1);
			ImGui::Text("%s", (mpn_ptr && *mpn_ptr) ? *mpn_ptr : "-");
			ImGui::TableSetColumnIndex(2);
			ImGui::Text("%s", (ver_ptr && *ver_ptr) ? *ver_ptr : "-");
			ImGui::TableSetColumnIndex(3);
			ImGui::Text("%d", order_id);
			ImGui::TableSetColumnIndex(4);
			{
				time_t t = (time_t)tc;
				struct tm* lt = localtime(&t);
				char buf[32];
				strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M", lt);
				ImGui::Text("%s", buf);
			}

			if (mpn_ptr) free_string(mpn_ptr);
			if (ver_ptr) free_string(ver_ptr);
		}
		ImGui::EndTable();
	}

	free_produced_project_vec(produced, nproduced);
}
