/* What log_write.blood assumes of C, checked by the compiler that builds IDF. */
#include <stdarg.h>
#include "esp_log.h"

_Static_assert(ESP_LOG_NONE == 0 && ESP_LOG_NONE < ESP_LOG_ERROR && sizeof(esp_log_level_t) == 4, "esp_log_level_t");
_Static_assert(sizeof(vprintf_like_t) == 4 && sizeof(va_list) == 12, "vprintf_like_t");
