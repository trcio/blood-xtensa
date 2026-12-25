/* What esp_aes_gcm.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "aes/esp_aes_gcm.h"
#include "mbedtls/aes.h"
#include "mbedtls/cipher.h"
#include "mbedtls/gcm.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(field, offset) _Static_assert(offsetof(esp_gcm_context, field) == (offset), #field)
AT(H, 0); AT(ghash, 16); AT(J0, 32); AT(HL, 48); AT(HH, 176); AT(ori_j0, 304); AT(iv, 320); AT(iv_len, 324); AT(aad_len, 328); AT(data_len, 336);
AT(mode, 340); AT(aad, 344); AT(aes_ctx, 348); AT(aes_ctx.key, 350); AT(gcm_state, 384); AT(ctx_soft, 388); IS(sizeof(esp_gcm_context), 392);
IS(sizeof(((esp_gcm_context *)0)->aad_len), 8); IS(sizeof(((esp_gcm_context *)0)->data_len), 4); IS(offsetof(esp_aes_context, key_bytes), 0);
IS(ESP_AES_GCM_STATE_INIT, 0); IS(ESP_AES_GCM_STATE_START, 1); IS(ESP_AES_GCM_STATE_UPDATE, 2); IS(ESP_AES_ENCRYPT, 1); IS(ESP_AES_DECRYPT, 0);
IS(MBEDTLS_CIPHER_ID_AES, 2); IS(MBEDTLS_ERR_GCM_AUTH_FAILED, -0x12); IS(MBEDTLS_ERR_GCM_BAD_INPUT, -0x14);
IS(MBEDTLS_ERR_AES_INVALID_KEY_LENGTH, -0x20); IS(MBEDTLS_ERR_CIPHER_ALLOC_FAILED, -0x6180);

#ifdef MBEDTLS_GCM_NON_AES_CIPHER_SOFT_FALLBACK
__attribute__((used)) static void gcm_numbers(void)
{
    __asm__ volatile(".weak blood_gcm_soft_bytes\n.set blood_gcm_soft_bytes, %0" :: "i"(sizeof(mbedtls_gcm_context_soft)));
}
#endif
