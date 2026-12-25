/* What esp_tls_crypto.blood takes from C, checked by the compiler that builds IDF. */
#include "mbedtls/sha1.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/error.h"
#if CONFIG_MBEDTLS_SHA1_C || CONFIG_MBEDTLS_HARDWARE_SHA
_Static_assert(sizeof(mbedtls_sha1_context) <= 96 && _Alignof(mbedtls_sha1_context) <= 4, "the room for a SHA-1");
#endif
_Static_assert(MBEDTLS_ERR_PLATFORM_FEATURE_UNSUPPORTED == -0x72, "the error without one");
