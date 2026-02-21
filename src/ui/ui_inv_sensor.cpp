#include <imgui.h>
#include <string>
#include <chrono>
#include <wc-api/wc-api-cpp.h>


std::string formatTimeDuration(time_t duration) {
    if( duration == 0) {
    	return std::string("Just Now");
    }
    else if (duration < 60) {
        return std::to_string(duration) + " sec";
    } else if (duration < 3600) {
        int minutes = duration / 60;
        int seconds = duration % 60;
        return std::to_string(minutes) + " min";
    } else if( duration < 86400 ) {
        int hours = duration / 3600;
        int minutes = (duration % 3600) / 60;
        int seconds = duration % 60;
        return std::to_string(hours) + " hr, " + std::to_string(minutes) + " min";
    }
    else if( duration > 1754780207) {
        return std::string("Never");
    }
    else {
	    int days = duration / 86400;
	    int hours = (duration % 86400) / 3600;
	    return std::to_string(days) + " days, " + std::to_string(hours) + " hr";
    }
}

enum SensorStatus {
    NotAvailable,
    NotRegistered,
    Registered
};

// Helper function to determine sensor status
// static SensorStatus getSensorStatus(Sensor **sensor) {
// 	bool status = sensor_check_registered(sensor);
//     if (!status) {
//         return SensorStatus::NotAvailable;
//     } else if (partType.empty()) {
//         return SensorStatus::FoundNoPartType;
//     } else {
//         return SensorStatus::FoundWithPartType;
//     }
// }

// Helper function to get status color
static ImU32 getStatusColor(SensorStatus status) {
	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4 dimmed = style.Colors[ImGuiCol_TabDimmed];
	ImVec4 defaultbg = style.Colors[ImGuiCol_TableRowBg];


    switch (status) {
        case SensorStatus::NotAvailable:
        	return ImColor(dimmed);
        default:
            return ImColor(defaultbg);
    }
}

static ImU32 getBorderColor(SensorStatus status) {

	ImGuiStyle& style = ImGui::GetStyle();
	ImVec4 sensor_found_color = style.Colors[ImGuiCol_HeaderActive];
	ImVec4 default_border = style.Colors[ImGuiCol_TableBorderLight];
    switch (status) {
        case SensorStatus::Registered:
            return ImColor(sensor_found_color);
        default:
            return ImColor(default_border);
    }
}


void drawSensorWidget(const char* name, DataCache** cache, Sensor** sensor, ImVec2 size = ImVec2(300, 150)) {

 	char **sn_ptr = nullptr;
    static char sn[33];

    uint64_t q  = 0;
    time_t last_updated = 0;

    Part **part = nullptr;
    char **ptype = nullptr;
    char **mpn = nullptr;
    char **mfg = nullptr;

    /* If sensor exists, check if assigned part */
    if( sensor != nullptr ){
		sn_ptr = sensor_get_serial(sensor);
		q = sensor_get_quantity(sensor);
    	snprintf(sn, 33, "%s\0", *sn_ptr);
		last_updated = sensor_get_last_updated(sensor);
    	part = cache_sensor_get_part(cache, sn_ptr);
    }

    /* Calculate time since last heard from sensor */
    time_t now = time(NULL);
    time_t timeSinceLastMessage = now - last_updated;


    /* Determine sensor status */
    SensorStatus status = NotAvailable;

    /* Change font size to something smaller */
    ImGui::PushFont(NULL, 13.0f);



    if ( nullptr == sensor ) {
    	status = NotAvailable;
    }
    else if( nullptr == part ) {
    	status = NotRegistered;
    }
    else {
    	status = Registered;
	    ptype = part_get_ptype(part);
	    mpn = part_get_mpn(part);
	    mfg = part_get_mfg(part);
		q = sensor_get_quantity(sensor);

    }

    // Get colors
    ImU32 backgroundColor = getStatusColor(status);
    ImU32 borderColor = getBorderColor(status);

    // Get current cursor position and available region
    ImVec2 cursorPos = ImGui::GetCursorScreenPos();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    // Draw rounded rectangle background
    float rounding = 8.0f;
    drawList->AddRectFilled(cursorPos,
                        ImVec2(cursorPos.x + size.x, cursorPos.y + size.y),
                        backgroundColor,
                        rounding);

    // Draw border (thicker for orange status)
    float borderThickness = (status == SensorStatus::Registered) ? 4.0f : 1.0f;
    drawList->AddRect(cursorPos,
                    ImVec2(cursorPos.x + size.x, cursorPos.y + size.y),
                    borderColor,
                    rounding,
                    0,
                    borderThickness);

    // Create invisible button for the widget area
    ImGui::InvisibleButton(name, size);

    // Draw text content
    ImVec2 textPos = ImVec2(cursorPos.x + 10, cursorPos.y + 10);
    ImU32 textColor = (status == SensorStatus::NotAvailable) ? IM_COL32(200, 200, 200, 255) : IM_COL32(0, 0, 0, 255);

    // Sensor name
    drawList->AddText(textPos, textColor, sn);
    textPos.y += 20;

    std::string timeText;
    switch( status ) {
      	case NotRegistered:
			// Time since last message
			timeText = "Last message: " + formatTimeDuration(timeSinceLastMessage);
			drawList->AddText(textPos, textColor, timeText.c_str());
			textPos.y += 20;
       		break;
        case Registered: {
	 			// Time since last message
				timeText = "Last message: " + formatTimeDuration(timeSinceLastMessage);
				drawList->AddText(textPos, textColor, timeText.c_str());
				textPos.y += 20;
				// Part type
				std::string partTypeText = "Part type: ";
				if( nullptr == ptype ) {
				   	partTypeText += "None";
				}
				else {
				  		partTypeText += std::string(*ptype);
				}
				drawList->AddText(textPos, textColor, partTypeText.c_str());
				textPos.y += 20;

				drawList->AddText(textPos, textColor, *mfg);
				textPos.y += 20;

				drawList->AddText(textPos, textColor, *mpn);
				textPos.y += 20;

				// Item count
				std::string itemCountText = "Items: " + std::to_string(q);
				drawList->AddText(textPos, textColor, itemCountText.c_str());
				break;
        	}
		default:
			break;
    }

    if( nullptr!= sn_ptr) {
    	memset( sn, '\0', 33);
    }

    ImGui::PopFont();
}
