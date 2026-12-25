/* What esp_sha.blood takes from C, checked by the compiler that builds IDF. */
#include "hal/sha_types.h"
#include "mbedtls/sha1.h"
#include "mbedtls/sha256.h"
#include "mbedtls/sha512.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
IS(SHA1, 0); IS(SHA2_256, 1); IS(SHA2_384, 2); IS(SHA2_512, 3);
_Static_assert(sizeof(mbedtls_sha1_context) <= 216 && sizeof(mbedtls_sha256_context) <= 216 && sizeof(mbedtls_sha512_context) <= 216, "the room for a context");
