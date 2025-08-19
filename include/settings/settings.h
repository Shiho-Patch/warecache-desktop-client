#ifndef WC_CLIENT_LOCAL_SETTINGS_H
#define WC_CLIENT_LOCAL_SETTINGS_H

#include <stddef.h>
#include <toml++/toml.hpp>
#include <ui/ui_view_settings.h>
#include <wc-api/wc-api-cpp.h>
#include <filesystem>

struct ServerSettings {
    std::string address;
    unsigned int port;
    bool https_enabled;

};

struct UISettings {
    enum view_type default_view;
};

struct LogSettings {
    uint16_t level;
    uint32_t output;
};

class WCSettings {

    public:
	    WCSettings(std::filesystem::path filename);
        ~WCSettings();

        /* Set the default settings internally */
        void set_default();

        /* Change file */
        void change_settings_file(const char *filename);

        /* Read data from file to object */
        bool read();

        /* Write data from object to file */
        void write();

        /* Write default data to file */
        void write_default();

		/** Accessor Functions **/
        std::string get_server_name();
        unsigned int get_server_port();
        bool get_server_https();
        enum view_type get_default_view();
        uint16_t get_log_level();
        uint32_t get_log_output();

        void set_server_name(char *addr);
        void set_server_port(unsigned int port);
        void set_server_https(bool en);
        void set_default_view(enum view_type view);
        void set_log_level(uint16_t level);
        void set_log_output(uint32_t output);

        ConfigFfi get_server_cfg();

    private:
        /* Parsed data; easier to keep here, to write or read later */
        toml::table data;

		/* File to read/write to */
		std::filesystem::path filename;

        /* Various Settings */
        ServerSettings server;
        UISettings ui;
        LogSettings log;

        /** Private functions **/
        void to_toml();
        
        /* Parse the current file */
        bool parse();
};

#endif