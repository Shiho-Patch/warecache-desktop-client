#ifndef WC_CLIENT_LOCAL_SETTINGS_H
#define WC_CLIENT_LOCAL_SETTINGS_H

#include <stddef.h>
#include <toml++/toml.hpp>
#include <ui/ui_view_settings.h>
#include <wc-api/wc-api-cpp.h>

struct ServerSettings {
    std::string address;
    unsigned int port;
    bool https_enabled;

};

struct UISettings {
    enum view_type default_view;
};

class WCSettings {

    public:
        WCSettings(const char* filename);
        ~WCSettings();

        /* Set the default settings internally */
        void set_default();

        /* Change file */
        bool change_settings_file(const char *filename);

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

        void set_server_name(char *addr);
        void set_server_port(unsigned int port);
        void set_server_https(bool en);
        void set_default_view(enum view_type view);

        ConfigFfi get_server_cfg();

    private:
        /* Parsed data; easier to keep here, to write or read later */
        toml::table data;

        /* File to read/write to */
        std::string filename;

        /* Various Settings */
        ServerSettings server;
        UISettings ui;

        /** Private functions **/
        void to_toml();
        
        /* Parse the current file */
        bool parse();
};

#endif