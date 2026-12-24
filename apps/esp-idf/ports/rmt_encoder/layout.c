/* The C types and constants rmt_encoder.blood spells out, checked by the compiler that builds IDF. The three encoders'
 * own structs are rmt_encoder.c's, which nothing else sees. */
#include <stddef.h>
#include "driver/rmt_encoder.h"
#include "src/rmt_private.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
_Static_assert(offsetof(rmt_encoder_t, encode) == 0 && offsetof(rmt_encoder_t, reset) == 4 && offsetof(rmt_encoder_t, del) == 8 && sizeof(rmt_encoder_t) == 12, "rmt_encoder_t");
_Static_assert(offsetof(rmt_channel_t, hw_mem_base) == 44 && sizeof(rmt_channel_t) == 72 + NAME && offsetof(rmt_tx_channel_t, base) == 0, "rmt_channel_t");
_Static_assert(offsetof(rmt_tx_channel_t, mem_off) == 80 + NAME && offsetof(rmt_tx_channel_t, mem_end) == 84 + NAME && offsetof(rmt_tx_channel_t, ping_pong_symbols) == 88 + NAME, "rmt_tx_channel_t");
_Static_assert(RMT_ENCODING_COMPLETE == 1 && RMT_ENCODING_MEM_FULL == 2 && sizeof(rmt_encode_state_t) == 4 && sizeof(rmt_symbol_word_t) == 4 && sizeof(bool) == 1, "states");
_Static_assert(offsetof(rmt_bytes_encoder_config_t, bit1) == 4 && offsetof(rmt_bytes_encoder_config_t, flags) == 8, "rmt_bytes_encoder_config_t");
_Static_assert(offsetof(rmt_simple_encoder_config_t, callback) == 0 && offsetof(rmt_simple_encoder_config_t, arg) == 4 && offsetof(rmt_simple_encoder_config_t, min_chunk_size) == 8, "rmt_simple_encoder_config_t");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
#if SOC_RMT_SUPPORT_DMA
#error "rmt_encoder.blood writes only to the channel's own memory: the ESP32's RMT has no DMA"
#endif
