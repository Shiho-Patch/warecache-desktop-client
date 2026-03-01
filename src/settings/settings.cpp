#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <settings/settings.h>
#include <toml++/toml.hpp>
#include <yder.h>
#include <fstream>

/* Default settings */
const char *default_server_address = "app.warecache.com";
const unsigned int default_server_port = 443;
const enum view_type default_view = project_view;
const char *api_version = "v1";
const uint16_t default_log_level = Y_LOG_LEVEL_INFO;
const uint32_t       default_log_output     = Y_LOG_MODE_CONSOLE;
const char* default_username = "";


WCSettings::WCSettings(std::filesystem::path filename) {
    this->filename = filename;
}

WCSettings::~WCSettings() {

}

bool WCSettings::parse() {
    try {
        this->data = toml::parse_file(this->filename.string());
        y_log_message(Y_LOG_LEVEL_INFO,
                      "Parsing settings file %s",
                      this->filename.c_str());
    }
    catch (const toml::parse_error& err) {
        y_log_message(Y_LOG_LEVEL_ERROR, "Could not parse settings file %s: %s", this->filename.c_str(), err.description().data() );
        return false;
    }


    /* Populate data fields with data from this->data */
    std::optional<std::string> parsed_server_address = this->data["server"]["address"].value<std::string>();
    std::optional<unsigned int> parsed_server_port = this->data["server"]["port"].value<unsigned int>();
    std::optional<bool> parsed_server_https = this->data["server"]["https"].value<bool>();
    std::optional<enum view_type> parsed_ui_default_view = this->data["ui"]["default_view"].value<enum view_type>();
    std::optional<uint16_t> parsed_log_level = this->data["log"]["level"].value<uint16_t>();
	std::optional<uint32_t> parsed_log_output = this->data["log"]["output"].value<uint32_t>();
    std::optional<std::string> parsed_user_username = this->data["user"]["username"].value<std::string>();


    /* Server Address */
    if (parsed_server_address) {
        this->server.address = *parsed_server_address;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server address found: %s", this->server.address.c_str());
    }
    else {
        y_log_message(Y_LOG_LEVEL_ERROR, "Server address missing");
        return false;
    }

    /* Server Port */
    if (parsed_server_port) {
        this->server.port = *parsed_server_port;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server port found: %u", this->server.port);

    }
    else {
        y_log_message(Y_LOG_LEVEL_ERROR, "Server port missing");
        return false;
    }

    /* Server HTTPS */
    if (parsed_server_https) {
        this->server.https_enabled = *parsed_server_https;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server HTTP setting found: %d", this->server.https_enabled);
    }
    else {
        y_log_message(Y_LOG_LEVEL_ERROR, "Server HTTPS missing");
        return false;
    }

    /* UI Default View */
    if (parsed_ui_default_view) {
        this->ui.default_view = *parsed_ui_default_view;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server ui default view: %u", this->ui.default_view);

    }
    else {
        this->ui.default_view = default_view;
        y_log_message(Y_LOG_LEVEL_WARNING, "UI Default view missing");
        return false;
    }

    /* Log Level */
    if (parsed_log_level) {
        this->log.level = *parsed_log_level;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server log level: %u", this->log.level);

    }
    else {
        this->log.level = default_log_level;
        y_log_message(Y_LOG_LEVEL_WARNING, "UI Default view missing");
        return false;
    }

    if (parsed_log_output) {
        this->log.output = *parsed_log_output;
        y_log_message(Y_LOG_LEVEL_DEBUG, "Server log level: %u", this->log.output);

    }
    else {
        this->log.output = default_log_output;
        y_log_message(Y_LOG_LEVEL_WARNING, "UI Default view missing");
        return false;
	}

	/* User */
	if ( parsed_user_username ) {
		this->user.username = *parsed_user_username;
		y_log_message(Y_LOG_LEVEL_DEBUG, "Saved username: %s", this->user.username.c_str());
	}
	else {
		this->user.username = default_username;
		y_log_message(Y_LOG_LEVEL_DEBUG, "No saved username");
	}

	return true;
}

void WCSettings::set_default(){
    this->server.address = default_server_address;
    this->server.https_enabled = true;
    this->server.port = default_server_port;
    this->ui.default_view = default_view;
    this->log.level = default_log_level;
	this->log.output           = default_log_output;
	this->user.username        = default_username;
}

WCSettings get_default_settings() {
	WCSettings defaults = WCSettings("");
	defaults.set_default();
	return defaults;
}


void WCSettings::change_settings_file(const char *filename){
    this->filename = filename;
}

/* Read data from file to object */
bool WCSettings::read(){
    return this->parse();
}

/* Write data from object to file */
void WCSettings::write(){
    this->to_toml();
    std::ofstream outfile(this->filename);
    outfile << this->data;
    outfile.close();
}

/* Write default data to file */
void WCSettings::write_default(){
    this->set_default();
    this->write();
}

/** Accessor Functions **/
std::string WCSettings::get_server_name(){
    return this->server.address;
}

unsigned int WCSettings::get_server_port(){
    return this->server.port;
}

bool WCSettings::get_server_https() {
    return this->server.https_enabled;
}

enum view_type WCSettings::get_default_view(){
    return this->ui.default_view;
}

uint16_t WCSettings::get_log_level(){
    return this->log.level;
}

uint32_t WCSettings::get_log_output(){
    return this->log.output;
}

std::string WCSettings::get_cache_path() {
	if (this->server.address.empty() || this->user.username.empty()) {
		return "";
	}

	std::filesystem::path cache_dir;
#if defined(_WIN32)
	const char* local_app_data = std::getenv("LOCALAPPDATA");
	if (local_app_data) {
		cache_dir = std::filesystem::path(local_app_data) / "warecache";
	} else {
		return "";
	}
#elif defined(__APPLE__)
	const char* home = std::getenv("HOME");
	if (home) {
		cache_dir = std::filesystem::path(home) / "Library" / "Caches" / "warecache";
	} else {
		return "";
	}
#else
	const char* xdg_cache = std::getenv("XDG_CACHE_HOME");
	if (xdg_cache && xdg_cache[0] != '\0') {
		cache_dir = std::filesystem::path(xdg_cache) / "warecache";
	} else {
		const char* home = std::getenv("HOME");
		if (home) {
			cache_dir = std::filesystem::path(home) / ".cache" / "warecache";
		} else {
			return "";
		}
	}
#endif

	/* Sanitize server address for use as directory name */
	std::string sanitized_addr = this->server.address;
	for (char& c : sanitized_addr) {
		if (c == '/' || c == '\\' || c == ':' || c == '*' ||
		    c == '?' || c == '"' || c == '<' || c == '>' || c == '|') {
			c = '_';
		}
	}

	std::string server_dir = sanitized_addr + "_" + std::to_string(this->server.port);
	cache_dir = cache_dir / server_dir / this->user.username / "cache.json";

	return cache_dir.string();
}

ConfigFfi WCSettings::get_server_cfg(){
    size_t len = this->server.address.length();
    char *url = (char *)calloc(len + 1, sizeof(char));
    strncpy(url, this->server.address.c_str(), len );
    ConfigFfi cfg = {
        .https = this->server.https_enabled,
        .base_url = url,
        .port = this->server.port,
        .version = (char*)api_version};
    return cfg;
}

std::string WCSettings::get_user_username() {
	return this->user.username;
}

std::string WCSettings::get_user_token() {
	return this->user.token;
}


void WCSettings::set_server_name(char *addr){
    this->server.address = addr;
}

void WCSettings::set_server_name(std::string addr){
    this->server.address = addr;
}

void WCSettings::set_server_port(unsigned int port){
    this->server.port = port;
    if( port == 443) {
        /* Should enable, since this is the default for this port */
        this->server.https_enabled = true;
    }
}

void WCSettings::set_server_https(bool en){
    this->server.https_enabled = en;
}

void WCSettings::set_default_view(enum view_type view){
    this->ui.default_view = view;
}

void WCSettings::set_log_level(uint16_t level){
    uint16_t setting;
    switch(level) {
        case Y_LOG_LEVEL_ERROR:
        case Y_LOG_LEVEL_WARNING:
        case Y_LOG_LEVEL_INFO:
            [[fallthrough]];
        case Y_LOG_LEVEL_DEBUG:
            setting = level;
            break;
        default:
            setting = default_log_level;
    }
    this->log.level = setting;
}

void WCSettings::set_log_output(uint32_t output){
    uint32_t setting;
    switch(output) {
        case Y_LOG_MODE_CONSOLE:
        case Y_LOG_MODE_SYSLOG:
        case Y_LOG_MODE_FILE:
            [[fallthrough]];
        case Y_LOG_MODE_JOURNALD:
            setting = output;
            break;
        default:
            setting = default_log_output;
    }
    this->log.output = setting;
}

void WCSettings::set_user_username(std::string username) {
	this->user.username = username;
}

void WCSettings::set_user_token(std::string token) {
	this->user.token = token;
}

/* Private functions */

/* Convert internal items to toml */
void WCSettings::to_toml(){
    this->data = toml::table {
        { "server", toml::table {
                {"address", this->server.address},
                {"port", this->server.port },
                {"https", this->server.https_enabled}
            }
        },
        {
            "ui", toml::table {
                {"default_view", this->ui.default_view}
            }
        },
        {
            "log", toml::table {
                {"level", this->log.level},
                {"output", this->log.output}
            }
        },
        {
			"user", toml::table {
				{"username", this->user.username}
            }
        }

    };
}
