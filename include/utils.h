#ifndef WC_UTILS_H
#define WC_UTILS_H

#include <stddef.h>
#include <imgui.h>

struct fonts_t {
	ImFont* main;
	ImFont* icons;
};

char *remove_escape_char(char *s, size_t len);
char *sanitize_redis_string(char *s);

#endif /* WC_UTILS_H */
