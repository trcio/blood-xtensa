/* The C types, registers and constants dac_continuous.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "dac_priv_dma.h"
#include "driver/dac_continuous.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_pm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "rom/lldesc.h"
#include "soc/sens_reg.h"

#define AT(field, offset) _Static_assert(offsetof(dac_continuous_config_t, field) == (offset), #field)
AT(chan_mask, 0); AT(desc_num, 4); AT(buf_size, 8); AT(freq_hz, 12); AT(offset, 16); AT(clk_src, 20); AT(chan_mode, 24);
_Static_assert(sizeof(dac_continuous_config_t) == 28 && DAC_CHANNEL_MASK_ALL == 3 && SOC_DAC_CHAN_NUM == 2 && DAC_CHANNEL_MODE_ALTER == 1 && DAC_DIGI_CLK_SRC_APLL == 12, "dac_continuous_config_t");
_Static_assert(sizeof(dac_event_data_t) == 12 && offsetof(dac_event_data_t, buf) == 0 && offsetof(dac_event_data_t, buf_size) == 4 && offsetof(dac_event_data_t, write_bytes) == 8, "dac_event_data_t");
_Static_assert(sizeof(dac_event_callbacks_t) == 8 && offsetof(dac_event_callbacks_t, on_convert_done) == 0 && offsetof(dac_event_callbacks_t, on_stop) == 4, "dac_event_callbacks_t");
_Static_assert(sizeof(lldesc_t) == 12 && offsetof(lldesc_t, buf) == 4 && offsetof(lldesc_t, qe) == 8 && LLDESC_HW_OWNED == 1 && LLDESC_SW_OWNED == 0, "lldesc_t");
_Static_assert(LLDESC_EOF_SHIFT == 30 && LLDESC_LENGTH_SHIFT == 12 && LLDESC_LENGTH_MASK == 0xfff000 && LLDESC_OWNER_SHIFT == 31, "lldesc_t");
_Static_assert(SENS_SAR_DAC_CTRL1_REG == 0x3ff48898 && SENS_DAC_DIG_FORCE == BIT(22) && SENS_DAC_CLK_INV == BIT(25), "DAC");
_Static_assert(DAC_DMA_EOF_INTR == 1 && DAC_DMA_TEOF_INTR == 2, "events");
_Static_assert(ESP_INTR_FLAG_LOWMED == 14 && ESP_INTR_FLAG_SHARED == 256 && ESP_INTR_FLAG_IRAM == 1024 && ESP_INTR_FLAG_INTRDISABLED == 2048, "interrupt flags");
_Static_assert(ESP_PM_APB_FREQ_MAX == 1 && ESP_PM_NO_LIGHT_SLEEP == 2 && ESP_ERR_TIMEOUT == 0x107 && queueSEND_TO_BACK == 0 && queueQUEUE_TYPE_MUTEX == 1, "constants");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_DMA) == 0x808 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
