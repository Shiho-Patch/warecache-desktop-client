#ifndef WC_UTILS_H
#define WC_UTILS_H

#include <stddef.h>

char *remove_escape_char(char *s, size_t len);
char *sanitize_redis_string(char *s);
#endif /* WC_UTILS_H */