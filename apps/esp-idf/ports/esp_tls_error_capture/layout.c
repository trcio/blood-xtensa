/* What esp_tls_error_capture.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_tls.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
IS(ESP_TLS_ERR_TYPE_UNKNOWN, 0); IS(ESP_TLS_ERR_TYPE_SYSTEM, 1); IS(ESP_TLS_ERR_TYPE_MBEDTLS, 2);
IS(ESP_TLS_ERR_TYPE_MBEDTLS_CERT_FLAGS, 3); IS(ESP_TLS_ERR_TYPE_ESP, 4); IS(ESP_TLS_ERR_TYPE_WOLFSSL, 5);
IS(ESP_TLS_ERR_TYPE_WOLFSSL_CERT_FLAGS, 6); IS(ESP_TLS_ERR_TYPE_MAX, 7);
_Static_assert(offsetof(esp_tls_last_error_t, last_error) == 0 && offsetof(esp_tls_last_error_t, esp_tls_error_code) == 4
               && offsetof(esp_tls_last_error_t, esp_tls_flags) == 8 && sizeof(esp_tls_last_error_t) == 12, "the public errors");
