#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string>
#include <vector>
#include <imgui.h>
#include <ui/ui_orders_view.h>
#include <ui/ui_boms.h>
#include <ui/ui_utils.h>
#include <wc-api/wc-api-cpp.h>
#include <yder.h>

/* ── Selection state ───────────────────────────────────────── */
static int    selected_order_id   = -1;
static std::string selected_source_name;

/* ── Popup open flags (bridge across BeginChild scopes) ──── */
static bool open_create_order_popup  = false;
static bool open_create_source_popup = false;

/* ── Status helpers ────────────────────────────────────────── */
static const char* status_label(int32_t s) {
    switch(s) {
        case 0: return "Draft";
        case 1: return "Pending";
        case 2: return "Confirmed";
        case 3: return "In Progress";
        case 4: return "Completed";
        case 5: return "Cancelled";
        default: return "Unknown";
    }
}

static ImVec4 status_color(int32_t s) {
    switch(s) {
        case 0: return ImVec4(0.6f, 0.6f, 0.6f, 1.0f);  /* Draft – grey     */
        case 1: return ImVec4(1.0f, 0.8f, 0.0f, 1.0f);  /* Pending – amber  */
        case 2: return ImVec4(0.2f, 0.6f, 1.0f, 1.0f);  /* Confirmed – blue */
        case 3: return ImVec4(0.1f, 0.8f, 0.3f, 1.0f);  /* InProgress–green */
        case 4: return ImVec4(0.4f, 1.0f, 0.4f, 1.0f);  /* Completed–bright */
        case 5: return ImVec4(1.0f, 0.3f, 0.3f, 1.0f);  /* Cancelled – red  */
        default: return ImVec4(1,1,1,1);
    }
}

static void format_timestamp(uint64_t ts, char* buf, size_t buf_sz) {
    if (ts == 0) {
        snprintf(buf, buf_sz, "-");
        return;
    }
    time_t t = (time_t)ts;
    struct tm* lt = localtime(&t);
    strftime(buf, buf_sz, "%Y-%m-%d %H:%M", lt);
}

/* ── Forward declarations ──────────────────────────────────── */
static void show_order_selector(DataCache** cache);
static void show_source_selector(DataCache** cache);
static void order_detail_panel(DataCache** cache);
static void source_detail_panel(DataCache** cache);
static void create_order_popup(DataCache** cache);
static void create_source_popup(DataCache** cache);

/* ── Main entry point ──────────────────────────────────────── */
void show_orders_view(DataCache** cache, ImGuiTableFlags table_flags, ImVec2 dimensions) {

    if (nullptr == cache) return;

    /* Deferred popup opens — must happen in the same window scope as BeginPopupModal */
    if (open_create_order_popup) {
        ImGui::OpenPopup("New Order");
        open_create_order_popup = false;
    }
    if (open_create_source_popup) {
        ImGui::OpenPopup("New Source");
        open_create_source_popup = false;
    }

    /* Render popups in the outer window scope (before the table/child nesting) */
    create_order_popup(cache);
    create_source_popup(cache);

    if (ImGui::BeginTable("orders_view_split", 2, table_flags)) {

        ImGui::TableSetupColumn("##OrderSearch", ImGuiTableColumnFlags_WidthFixed, 100);
        ImGui::TableSetupColumn("##OrderInfo",   ImGuiTableColumnFlags_WidthStretch);

        imgui_LockTableLayoutWithMinColumnWidth(300);
        ImGui::TableNextRow();

        /* ── Left panel ───────────────────────────────────── */
        ImGui::TableSetColumnIndex(0);
        ImVec2 search_dim = ImVec2(
            ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
            dimensions.y - ImGui::GetStyle().WindowPadding.y);
        ImGui::BeginChild("Order Selector", search_dim);
        {
            ImGuiTabBarFlags tb_flags = ImGuiTabBarFlags_FittingPolicyScroll;
            if (ImGui::BeginTabBar("Order Selectors", tb_flags)) {
                if (ImGui::BeginTabItem("Orders")) {
                    show_order_selector(cache);
                    ImGui::EndTabItem();
                }
                if (ImGui::BeginTabItem("Sources")) {
                    show_source_selector(cache);
                    ImGui::EndTabItem();
                }
                ImGui::EndTabBar();
            }
        }
        ImGui::EndChild();

        /* ── Right panel ──────────────────────────────────── */
        ImGui::TableSetColumnIndex(1);
        ImVec2 info_dim = ImVec2(
            ImGui::GetContentRegionAvail().x - ImGui::GetStyle().WindowPadding.x,
            dimensions.y - ImGui::GetStyle().WindowPadding.y);
        ImGui::BeginChild("Order Information", info_dim);
        {
            if (selected_order_id >= 0)
                order_detail_panel(cache);
            else if (!selected_source_name.empty())
                source_detail_panel(cache);
            else
                ImGui::Text("Select an order or source from the left panel.");
        }
        ImGui::EndChild();

        ImGui::EndTable();
    }
}

/* ── Orders list (left panel tab) ──────────────────────────── */
static void show_order_selector(DataCache** cache) {

    if (ImGui::Button("Create Order")) {
        open_create_order_popup = true;
    }
    ImGui::Separator();

    static ImGuiTableFlags flags =
        ImGuiTableFlags_BordersV |
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_HighlightHoveredColumn |
        ImGuiTableFlags_NoBordersInBody |
        ImGuiTableFlags_ScrollY;

    ProductionOrder*** orders = nullptr;
    size_t norders = cache_get_all_orders(cache, &orders);

    if (ImGui::BeginTable("orders_list", 4, flags)) {
        ImGui::TableSetupColumn("ID",        ImGuiTableColumnFlags_NoHide | ImGuiTableColumnFlags_WidthFixed, 40);
        ImGui::TableSetupColumn("Requestor", ImGuiTableColumnFlags_NoHide);
        ImGui::TableSetupColumn("Status",    ImGuiTableColumnFlags_WidthFixed, 90);
        ImGui::TableSetupColumn("Date",      ImGuiTableColumnFlags_WidthFixed, 120);
        ImGui::TableHeadersRow();

        for (size_t i = 0; i < norders; i++) {
            ProductionOrder** order = orders[i];
            if (order == nullptr) continue;

            int32_t  id     = production_order_get_id(order);
            char**   req    = production_order_get_requestor(order);
            int32_t  status = production_order_get_status(order);
            uint64_t ts     = production_order_get_time_created(order);

            char date_buf[32];
            format_timestamp(ts, date_buf, sizeof(date_buf));

            ImGui::TableNextRow();

            /* ID — selectable spans the full row */
            ImGui::TableSetColumnIndex(0);
            bool is_selected = (selected_order_id == id);

            char id_label[32];
            snprintf(id_label, sizeof(id_label), "%d##order_%d", id, id);
            if (ImGui::Selectable(id_label, is_selected,
                    ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap)) {
                selected_order_id = id;
                selected_source_name.clear();
            }

            /* Requestor */
            ImGui::TableSetColumnIndex(1);
            if (req) {
                ImGui::Text("%s", *req);
                free_string(req);
            }

            /* Status */
            ImGui::TableSetColumnIndex(2);
            ImGui::TextColored(status_color(status), "%s", status_label(status));

            /* Date */
            ImGui::TableSetColumnIndex(3);
            ImGui::Text("%s", date_buf);
        }

        ImGui::EndTable();
    }

    if (norders > 0) {
        free_production_order_vec(orders, norders);
    }
}

/* ── Sources list (left panel tab) ─────────────────────────── */
static void show_source_selector(DataCache** cache) {

    if (ImGui::Button("Create Source")) {
        open_create_source_popup = true;
    }
    ImGui::Separator();

    static ImGuiTableFlags flags =
        ImGuiTableFlags_BordersV |
        ImGuiTableFlags_BordersOuterH |
        ImGuiTableFlags_Resizable |
        ImGuiTableFlags_RowBg |
        ImGuiTableFlags_NoBordersInBody |
        ImGuiTableFlags_ScrollY;

    OrderSource*** sources = nullptr;
    size_t nsources = cache_get_all_order_sources(cache, &sources);

    if (ImGui::BeginTable("sources_list", 1, flags)) {
        ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_NoHide);
        ImGui::TableHeadersRow();

        for (size_t i = 0; i < nsources; i++) {
            OrderSource** src = sources[i];
            if (src == nullptr) continue;

            char** name = order_source_get_name(src);
            if (name == nullptr) continue;

            ImGui::TableNextRow();
            ImGui::TableNextColumn();

            bool is_selected = (selected_source_name == *name);
            if (ImGui::Selectable(*name, is_selected, ImGuiSelectableFlags_SpanAllColumns)) {
                selected_source_name = *name;
                selected_order_id = -1;
            }

            free_string(name);
        }

        ImGui::EndTable();
    }

    if (nsources > 0) {
        free_order_source_vec(sources, nsources);
    }
}

/* ── Order detail (right panel) ────────────────────────────── */
static void order_detail_panel(DataCache** cache) {

    ProductionOrder** order = cache_get_order(cache, selected_order_id);
    if (order == nullptr) {
        ImGui::Text("Order %d not found.", selected_order_id);
        return;
    }

    int32_t  id     = production_order_get_id(order);
    char**   req    = production_order_get_requestor(order);
    int32_t  status = production_order_get_status(order);
    uint64_t t_created   = production_order_get_time_created(order);
    uint64_t t_completed = production_order_get_time_completed(order);
    size_t   nlines = production_order_get_line_count(order);

    char created_buf[32], completed_buf[32];
    format_timestamp(t_created,   created_buf,   sizeof(created_buf));
    format_timestamp(t_completed, completed_buf, sizeof(completed_buf));

    ImGuiTabBarFlags tb_flags = ImGuiTabBarFlags_FittingPolicyScroll;
    if (ImGui::BeginTabBar("Order Info", tb_flags)) {

        /* ── Info tab ─────────────────────────────────────── */
        if (ImGui::BeginTabItem("Info")) {
            ImGui::Text("Order #%d", id);
            ImGui::Separator();

            ImGui::Text("Requestor: %s", req ? *req : "-");
            ImGui::Text("Created:   %s", created_buf);
            ImGui::Text("Completed: %s", completed_buf);

            ImGui::Spacing();
            ImGui::Text("Status:");
            ImGui::SameLine();
            ImGui::TextColored(status_color(status), "%s", status_label(status));

            /* Status change dropdown */
            static bool show_status_error = false;
            ImGui::SameLine();
            /* Only show valid manual transitions for current status:
             *   Draft(0)      → Pending(1), Cancelled(5)
             *   Pending(1)    → Confirmed(2), Cancelled(5)
             *   Confirmed(2)  → Cancelled(5)
             *   InProgress(3) → Cancelled(5)
             *   Completed(4)  → (none)
             *   Cancelled(5)  → (none)
             */
            {
                const int *targets = nullptr;
                int ntargets = 0;
                static const int from_draft[]      = { 1, 5 };
                static const int from_pending[]    = { 2, 5 };
                static const int from_confirmed[]  = { 5 };
                static const int from_inprogress[] = { 5 };
                switch (status) {
                    case 0: targets = from_draft;      ntargets = 2; break;
                    case 1: targets = from_pending;    ntargets = 2; break;
                    case 2: targets = from_confirmed;  ntargets = 1; break;
                    case 3: targets = from_inprogress; ntargets = 1; break;
                    default: break;
                }
                if (ntargets > 0 && ImGui::BeginCombo("##change_status", "Change...")) {
                    for (int i = 0; i < ntargets; i++) {
                        if (ImGui::Selectable(status_label(targets[i]))) {
                            if (!cache_update_order_status(cache, id, targets[i])) {
                                show_status_error = true;
                            }
                        }
                    }
                    ImGui::EndCombo();
                }
            }

            if (show_status_error) {
                ImGui::OpenPopup("Status Error");
                show_status_error = false;
            }
            if (ImGui::BeginPopupModal("Status Error", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGui::Text("Failed to update order status.");
                if (ImGui::Button("OK", ImVec2(120, 0))) {
                    ImGui::CloseCurrentPopup();
                }
                ImGui::EndPopup();
            }

            /* Summary totals */
            ImGui::Spacing();
            ImGui::Separator();
            int total_ordered = 0, total_completed = 0;
            for (size_t i = 0; i < nlines; i++) {
                total_ordered   += production_order_get_line_q_ordered(order, i);
                total_completed += production_order_get_line_q_completed(order, i);
            }
            ImGui::Text("Total Ordered: %d  |  Total Completed: %d  |  Remaining: %d",
                        total_ordered, total_completed, total_ordered - total_completed);

            /* Delete button — only allow deleting Draft orders */
            ImGui::Spacing();
            if (status == 0) {
                if (ImGui::Button("Delete Order")) {
                    if (cache_delete_order(cache, id)) {
                        selected_order_id = -1;
                    }
                }
            }

            ImGui::EndTabItem();
        }

        /* ── Line items tab ───────────────────────────────── */
        if (ImGui::BeginTabItem("Order Lines")) {

            static ImGuiTableFlags line_flags =
                ImGuiTableFlags_SizingStretchProp |
                ImGuiTableFlags_Resizable |
                ImGuiTableFlags_BordersOuter |
                ImGuiTableFlags_BordersV |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_ScrollY;

            if (ImGui::BeginTable("OrderLines", 6, line_flags)) {
                ImGui::TableSetupColumn("#",           ImGuiTableColumnFlags_WidthFixed, 30);
                ImGui::TableSetupColumn("Project MPN", ImGuiTableColumnFlags_NoHide);
                ImGui::TableSetupColumn("Version",     ImGuiTableColumnFlags_WidthFixed, 70);
                ImGui::TableSetupColumn("Ordered",     ImGuiTableColumnFlags_WidthFixed, 70);
                ImGui::TableSetupColumn("Completed",   ImGuiTableColumnFlags_WidthFixed, 80);
                ImGui::TableSetupColumn("Deficit",     ImGuiTableColumnFlags_WidthFixed, 70);
                ImGui::TableHeadersRow();

                for (size_t i = 0; i < nlines; i++) {
                    char**  mpn = production_order_get_line_project_mpn(order, i);
                    char**  ver = production_order_get_line_project_version(order, i);
                    int32_t q_o = production_order_get_line_q_ordered(order, i);
                    int32_t q_c = production_order_get_line_q_completed(order, i);
                    int32_t deficit = q_o - q_c;

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%zu", i + 1);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text("%s", mpn ? *mpn : "-");

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%s", ver ? *ver : "-");

                    ImGui::TableSetColumnIndex(3);
                    ImGui::Text("%d", q_o);

                    ImGui::TableSetColumnIndex(4);
                    ImGui::Text("%d", q_c);

                    ImGui::TableSetColumnIndex(5);
                    if (deficit > 0)
                        ImGui::TextColored(ImVec4(1.0f, 0.8f, 0.0f, 1.0f), "%d", deficit);
                    else
                        ImGui::TextColored(ImVec4(0.2f, 1.0f, 0.2f, 1.0f), "%d", deficit);

                    if (mpn) free_string(mpn);
                    if (ver) free_string(ver);
                }

                ImGui::EndTable();
            }

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    if (req) free_string(req);
    free_production_order(order);
}

/* ── Source detail (right panel) ───────────────────────────── */
static void source_detail_panel(DataCache** cache) {

    OrderSource** src = cache_get_order_source(cache, selected_source_name.c_str());
    if (src == nullptr) {
        ImGui::Text("Source \"%s\" not found.", selected_source_name.c_str());
        return;
    }

    char** name = order_source_get_name(src);
    char** info = order_source_get_contact_info(src);

    ImGuiTabBarFlags tb_flags = ImGuiTabBarFlags_FittingPolicyScroll;
    if (ImGui::BeginTabBar("Source Info", tb_flags)) {

        /* ── Info tab ─────────────────────────────────────── */
        if (ImGui::BeginTabItem("Info")) {
            ImGui::Text("Source: %s", name ? *name : "-");
            ImGui::Separator();

            if (info) {
                /* Extract known fields from JSON and display with labels */
                const char* s = *info;
                auto extract = [](const char* json, const char* key, char* out, size_t out_sz) {
                    char pattern[64];
                    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
                    const char* p = strstr(json, pattern);
                    if (!p) { out[0] = '\0'; return; }
                    p += strlen(pattern);
                    while (*p == ' ' || *p == '"') p++;
                    size_t i = 0;
                    while (*p && *p != '"' && i < out_sz - 1) out[i++] = *p++;
                    out[i] = '\0';
                };

                char ci_name[256], ci_email[256], ci_phone[128], ci_account[128];
                extract(s, "name",    ci_name,    sizeof(ci_name));
                extract(s, "email",   ci_email,   sizeof(ci_email));
                extract(s, "phone",   ci_phone,   sizeof(ci_phone));
                extract(s, "account", ci_account, sizeof(ci_account));

                if (ci_name[0])    ImGui::Text("Name:    %s", ci_name);
                if (ci_email[0])   ImGui::Text("Email:   %s", ci_email);
                if (ci_phone[0])   ImGui::Text("Phone:   %s", ci_phone);
                if (ci_account[0]) ImGui::Text("Account: %s", ci_account);

                /* If none of the known fields matched, show the raw string */
                if (!ci_name[0] && !ci_email[0] && !ci_phone[0] && !ci_account[0]) {
                    ImGui::TextWrapped("%s", s);
                }
            } else {
                ImGui::TextDisabled("No contact information.");
            }

            ImGui::Spacing();
            if (ImGui::Button("Delete Source")) {
                if (cache_delete_order_source(cache, selected_source_name.c_str())) {
                    selected_source_name.clear();
                }
            }

            ImGui::EndTabItem();
        }

        /* ── Orders from this source ──────────────────────── */
        if (ImGui::BeginTabItem("Orders")) {

            static ImGuiTableFlags flags =
                ImGuiTableFlags_BordersV |
                ImGuiTableFlags_BordersOuterH |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_ScrollY;

            ProductionOrder*** all_orders = nullptr;
            size_t norders = cache_get_all_orders(cache, &all_orders);

            if (ImGui::BeginTable("SourceOrders", 3, flags)) {
                ImGui::TableSetupColumn("ID",     ImGuiTableColumnFlags_WidthFixed, 50);
                ImGui::TableSetupColumn("Status", ImGuiTableColumnFlags_WidthFixed, 90);
                ImGui::TableSetupColumn("Date",   ImGuiTableColumnFlags_NoHide);
                ImGui::TableHeadersRow();

                for (size_t i = 0; i < norders; i++) {
                    ProductionOrder** o = all_orders[i];
                    if (o == nullptr) continue;

                    char** o_req = production_order_get_requestor(o);
                    if (o_req == nullptr) continue;

                    /* Filter: only show orders from this source */
                    bool match = (selected_source_name == *o_req);
                    free_string(o_req);
                    if (!match) continue;

                    int32_t  o_id  = production_order_get_id(o);
                    int32_t  o_st  = production_order_get_status(o);
                    uint64_t o_ts  = production_order_get_time_created(o);

                    char date_buf[32];
                    format_timestamp(o_ts, date_buf, sizeof(date_buf));

                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    char lbl[32];
                    snprintf(lbl, sizeof(lbl), "%d##so_%d", o_id, o_id);
                    ImGuiTreeNodeFlags nf =
                        ImGuiTreeNodeFlags_Leaf |
                        ImGuiTreeNodeFlags_NoTreePushOnOpen |
                        ImGuiTreeNodeFlags_SpanFullWidth;
                    if (selected_order_id == o_id) nf |= ImGuiTreeNodeFlags_Selected;
                    ImGui::TreeNodeEx(lbl, nf);
                    if (ImGui::IsItemClicked()) {
                        selected_order_id = o_id;
                        selected_source_name.clear();
                    }

                    ImGui::TableSetColumnIndex(1);
                    ImGui::TextColored(status_color(o_st), "%s", status_label(o_st));

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%s", date_buf);
                }

                ImGui::EndTable();
            }

            if (norders > 0) {
                free_production_order_vec(all_orders, norders);
            }

            ImGui::EndTabItem();
        }

        ImGui::EndTabBar();
    }

    if (name) free_string(name);
    if (info) free_string(info);
    free_order_source(src);
}

/* ── Create Order popup ───────────────────────────────────── */
static void create_order_popup(DataCache** cache) {
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (!ImGui::BeginPopupModal("New Order", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }

    /* Requestor from source dropdown */
    static char requestor_buf[256] = "";
    static int  selected_src_idx = -1;

    OrderSource*** sources = nullptr;
    size_t nsources = cache_get_all_order_sources(cache, &sources);

    ImGui::Text("Requestor:");
    if (ImGui::BeginCombo("##requestor", requestor_buf[0] ? requestor_buf : "Select source...")) {
        for (size_t i = 0; i < nsources; i++) {
            if (sources[i] == nullptr) continue;
            char** sn = order_source_get_name(sources[i]);
            if (sn == nullptr) continue;

            bool is_sel = (selected_src_idx == (int)i);
            if (ImGui::Selectable(*sn, is_sel)) {
                selected_src_idx = (int)i;
                snprintf(requestor_buf, sizeof(requestor_buf), "%s", *sn);
            }
            free_string(sn);
        }
        ImGui::EndCombo();
    }

    if (nsources > 0) {
        free_order_source_vec(sources, nsources);
    }

    /* ── Add line item via project search ───────────────────── */
    struct LineEntry {
        char     mpn[128];
        char     name[256];
        char     version[64];
        uint64_t ipn;
        int      quantity;
    };
    static std::vector<LineEntry> lines;
    static Prj** selected_prj = nullptr;
    static char  selected_version[64] = "";
    static int   line_quantity = 1;

    ImGui::Separator();
    ImGui::Text("Add Line Item:");

    prj_search_dropdown(cache, &selected_prj);
    ImGui::SameLine();

    /* Version combo — blank when no project selected */
    char** ver_names = nullptr;
    size_t nvers = 0;

    if (selected_prj != nullptr) {
        if (selected_version[0] == '\0') {
            char* latest = nullptr;
            prj_get_latest_version_name(selected_prj, &latest);
            if (latest) {
                snprintf(selected_version, sizeof(selected_version), "%s", latest);
                free_string(&latest);
            }
        }
        nvers = prj_get_version_names(selected_prj, &ver_names);
    }

    ImGui::SetNextItemWidth(150);
    if (ImGui::BeginCombo("##version", selected_version)) {
        for (size_t i = 0; i < nvers; i++) {
            bool is_sel = (strcmp(selected_version, ver_names[i]) == 0);
            if (ImGui::Selectable(ver_names[i], is_sel)) {
                snprintf(selected_version, sizeof(selected_version), "%s", ver_names[i]);
            }
        }
        ImGui::EndCombo();
    }

    if (nvers > 0 && ver_names) free_string_vec(ver_names, nvers);

    ImGui::SameLine();
    ImGui::SetNextItemWidth(100);
    ImGui::InputInt("##qty", &line_quantity);
    if (line_quantity < 1) line_quantity = 1;

    ImGui::SameLine();
    if (ImGui::Button("Add Line") && selected_prj != nullptr) {
        LineEntry le = {};
        char* pn = nullptr;
        prj_get_pn(selected_prj, &pn);
        if (pn) {
            snprintf(le.mpn, sizeof(le.mpn), "%s", pn);
            free_string(&pn);
        }
        char* nm = nullptr;
        prj_get_name(selected_prj, &nm);
        if (nm) {
            snprintf(le.name, sizeof(le.name), "%s", nm);
            free_string(&nm);
        }
        le.ipn = prj_get_ipn(selected_prj);
        snprintf(le.version, sizeof(le.version), "%s", selected_version);
        le.quantity = line_quantity;
        lines.push_back(le);

        /* Reset for next line */
        selected_version[0] = '\0';
        line_quantity = 1;
    }

    /* ── Show added lines (editable quantity + version per line) ── */
    if (!lines.empty()) {
        ImGui::Separator();
        ImGui::Text("Order Lines (%zu):", lines.size());

        if (ImGui::BeginTable("##new_order_lines", 4,
                ImGuiTableFlags_BordersOuter | ImGuiTableFlags_RowBg)) {
            ImGui::TableSetupColumn("Project",  ImGuiTableColumnFlags_NoHide);
            ImGui::TableSetupColumn("Version", ImGuiTableColumnFlags_WidthFixed, 140);
            ImGui::TableSetupColumn("Qty",     ImGuiTableColumnFlags_WidthFixed, 100);
            ImGui::TableSetupColumn("##rm",    ImGuiTableColumnFlags_WidthFixed, 60);
            ImGui::TableHeadersRow();

            int remove_idx = -1;
            for (size_t i = 0; i < lines.size(); i++) {
                ImGui::PushID((int)i);
                ImGui::TableNextRow();

                /* Project name (read-only — set by search dropdown) */
                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s", lines[i].name);

                /* Version (combo box per line) */
                ImGui::TableSetColumnIndex(1);
                ImGui::SetNextItemWidth(-FLT_MIN);
                {
                    Prj** prj = cache_get_prj(cache, lines[i].ipn);
                    if (prj) {
                        char** ver_names = nullptr;
                        size_t nvers = prj_get_version_names(prj, &ver_names);
                        if (ImGui::BeginCombo("##ver", lines[i].version)) {
                            for (size_t v = 0; v < nvers; v++) {
                                bool is_sel = (strcmp(lines[i].version, ver_names[v]) == 0);
                                if (ImGui::Selectable(ver_names[v], is_sel)) {
                                    snprintf(lines[i].version, sizeof(lines[i].version),
                                             "%s", ver_names[v]);
                                }
                            }
                            ImGui::EndCombo();
                        }
                        if (nvers > 0 && ver_names) free_string_vec(ver_names, nvers);
                        free_prj(prj);
                    } else {
                        ImGui::Text("%s", lines[i].version);
                    }
                }

                /* Quantity (editable per line) */
                ImGui::TableSetColumnIndex(2);
                ImGui::SetNextItemWidth(-FLT_MIN);
                ImGui::InputInt("##qty", &lines[i].quantity);
                if (lines[i].quantity < 1) lines[i].quantity = 1;

                /* Remove */
                ImGui::TableSetColumnIndex(3);
                if (ImGui::SmallButton("Remove")) {
                    remove_idx = (int)i;
                }

                ImGui::PopID();
            }
            ImGui::EndTable();

            if (remove_idx >= 0) {
                lines.erase(lines.begin() + remove_idx);
            }
        }
    }

    ImGui::Separator();

    bool can_submit = (requestor_buf[0] != '\0' && !lines.empty());

    if (!can_submit) ImGui::BeginDisabled();
    if (ImGui::Button("Create", ImVec2(120, 0))) {
        /* Build parallel arrays for cache_create_order */
        size_t n = lines.size();
        std::vector<const char*> mpns(n);
        std::vector<const char*> vers(n);
        std::vector<int32_t>     qtys(n);
        for (size_t i = 0; i < n; i++) {
            mpns[i] = lines[i].mpn;
            vers[i] = lines[i].version;
            qtys[i] = lines[i].quantity;
        }

        if (cache_create_order(cache, requestor_buf, mpns.data(), vers.data(), qtys.data(), n)) {
            /* Reset form */
            requestor_buf[0] = '\0';
            selected_src_idx = -1;
            selected_prj = nullptr;
            selected_version[0] = '\0';
            line_quantity = 1;
            lines.clear();
            ImGui::CloseCurrentPopup();
        }
    }
    if (!can_submit) ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        requestor_buf[0] = '\0';
        selected_src_idx = -1;
        selected_prj = nullptr;
        selected_version[0] = '\0';
        line_quantity = 1;
        lines.clear();
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

/* ── Create Source popup ──────────────────────────────────── */
static void create_source_popup(DataCache** cache) {
    ImVec2 center = ImGui::GetMainViewport()->GetCenter();
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

    if (!ImGui::BeginPopupModal("New Source", NULL, ImGuiWindowFlags_AlwaysAutoResize)) {
        return;
    }

    static char name_buf[256] = "";
    static char contact_name[256] = "";
    static char contact_email[256] = "";
    static char contact_phone[128] = "";
    static char contact_account[128] = "";

    ImGui::Text("Source Name:");
    ImGui::InputText("##src_name", name_buf, sizeof(name_buf));

    ImGui::Spacing();
    ImGui::Text("Contact Information:");
    ImGui::InputTextWithHint("Name",    "Contact name",     contact_name,    sizeof(contact_name));
    ImGui::InputTextWithHint("Email",   "email@example.com", contact_email,  sizeof(contact_email));
    ImGui::InputTextWithHint("Phone",   "+1 555-0100",      contact_phone,   sizeof(contact_phone));
    ImGui::InputTextWithHint("Account", "Account number",   contact_account, sizeof(contact_account));

    ImGui::Separator();

    bool can_submit = (name_buf[0] != '\0');
    if (!can_submit) ImGui::BeginDisabled();
    if (ImGui::Button("Create", ImVec2(120, 0))) {
        /* Build JSON only from non-empty fields */
        char ci_json[1024] = "";
        bool has_field = false;
        int off = snprintf(ci_json, sizeof(ci_json), "{");
        if (contact_name[0]) {
            off += snprintf(ci_json + off, sizeof(ci_json) - off,
                            "%s\"name\":\"%s\"", has_field ? "," : "", contact_name);
            has_field = true;
        }
        if (contact_email[0]) {
            off += snprintf(ci_json + off, sizeof(ci_json) - off,
                            "%s\"email\":\"%s\"", has_field ? "," : "", contact_email);
            has_field = true;
        }
        if (contact_phone[0]) {
            off += snprintf(ci_json + off, sizeof(ci_json) - off,
                            "%s\"phone\":\"%s\"", has_field ? "," : "", contact_phone);
            has_field = true;
        }
        if (contact_account[0]) {
            off += snprintf(ci_json + off, sizeof(ci_json) - off,
                            "%s\"account\":\"%s\"", has_field ? "," : "", contact_account);
            has_field = true;
        }
        snprintf(ci_json + off, sizeof(ci_json) - off, "}");

        const char* ci = has_field ? ci_json : nullptr;
        if (cache_create_order_source(cache, name_buf, ci)) {
            name_buf[0] = '\0';
            contact_name[0] = '\0';
            contact_email[0] = '\0';
            contact_phone[0] = '\0';
            contact_account[0] = '\0';
            ImGui::CloseCurrentPopup();
        }
    }
    if (!can_submit) ImGui::EndDisabled();

    ImGui::SameLine();
    if (ImGui::Button("Cancel", ImVec2(120, 0))) {
        name_buf[0] = '\0';
        contact_name[0] = '\0';
        contact_email[0] = '\0';
        contact_phone[0] = '\0';
        contact_account[0] = '\0';
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}
