/* The C types and constants adc_continuous.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "adc_continuous_internal.h"
#include "driver/gpio.h"
#include "esp_adc/adc_continuous.h"
#include "esp_heap_caps.h"
#include "esp_pm.h"
#include "hal/adc_hal.h"
#include "hal/dma_types.h"
#include "soc/soc_caps.h"

#define AT(field, offset) _Static_assert(offsetof(adc_continuous_ctx_t, field) == (offset), #field)
AT(rx_dma_buf, 0); AT(hal, 4); AT(hal.rx_desc, 4); AT(ringbuf_hdl, 36); AT(ringbuf_storage, 40); AT(ringbuf_struct, 44); AT(ringbuf_size, 48);
AT(rx_eof_desc_addr, 52); AT(fsm, 56); AT(use_adc1, 60); AT(use_adc2, 61); AT(adc1_atten, 64); AT(adc2_atten, 68); AT(hal_digi_ctrlr_cfg, 72);
AT(cbs.on_conv_done, 100); AT(cbs.on_pool_ovf, 104); AT(user_data, 108); AT(pm_lock, 112); AT(flags, 116); AT(adc_dma, 124); AT(adc_intr_func, 132);
_Static_assert(sizeof(adc_continuous_ctx_t) == 136 && sizeof(adc_dma_t) == 8 && ADC_FSM_INIT == 0 && ADC_FSM_STARTED == 1, "adc_continuous_ctx_t");
#define CONTROLLER(field, offset) _Static_assert(offsetof(adc_hal_digi_ctrlr_cfg_t, field) == (offset), "adc_hal_digi_ctrlr_cfg_t." #field)
CONTROLLER(adc_pattern_len, 0); CONTROLLER(adc_pattern, 4); CONTROLLER(sample_freq_hz, 8); CONTROLLER(conv_mode, 12); CONTROLLER(clk_src, 20); CONTROLLER(clk_src_freq_hz, 24);
_Static_assert(sizeof(adc_continuous_handle_cfg_t) == 12 && offsetof(adc_continuous_handle_cfg_t, max_store_buf_size) == 0 && offsetof(adc_continuous_handle_cfg_t, conv_frame_size) == 4 && offsetof(adc_continuous_handle_cfg_t, flags) == 8, "adc_continuous_handle_cfg_t");
_Static_assert(sizeof(adc_continuous_config_t) == 20 && offsetof(adc_continuous_config_t, pattern_num) == 0 && offsetof(adc_continuous_config_t, adc_pattern) == 4, "adc_continuous_config_t");
_Static_assert(offsetof(adc_continuous_config_t, sample_freq_hz) == 8 && offsetof(adc_continuous_config_t, conv_mode) == 12 && offsetof(adc_continuous_config_t, format) == 16, "adc_continuous_config_t");
_Static_assert(sizeof(adc_digi_pattern_config_t) == 4 && offsetof(adc_digi_pattern_config_t, atten) == 0 && offsetof(adc_digi_pattern_config_t, channel) == 1, "adc_digi_pattern_config_t");
_Static_assert(offsetof(adc_digi_pattern_config_t, unit) == 2 && offsetof(adc_digi_pattern_config_t, bit_width) == 3, "adc_digi_pattern_config_t");
_Static_assert(sizeof(adc_hal_dma_config_t) == 12 && offsetof(adc_hal_dma_config_t, eof_desc_num) == 0 && offsetof(adc_hal_dma_config_t, eof_step) == 4 && offsetof(adc_hal_dma_config_t, eof_num) == 8, "adc_hal_dma_config_t");
_Static_assert(sizeof(gpio_config_t) == 24 && offsetof(gpio_config_t, pin_bit_mask) == 0 && offsetof(gpio_config_t, mode) == 8 && offsetof(gpio_config_t, intr_type) == 20 && GPIO_MODE_DISABLE == 0, "gpio_config_t");
_Static_assert(sizeof(adc_continuous_evt_data_t) == 8 && offsetof(adc_continuous_evt_data_t, conv_frame_buffer) == 0 && offsetof(adc_continuous_evt_data_t, size) == 4, "adc_continuous_evt_data_t");
_Static_assert(sizeof(adc_continuous_evt_cbs_t) == 8 && offsetof(adc_continuous_evt_cbs_t, on_conv_done) == 0 && offsetof(adc_continuous_evt_cbs_t, on_pool_ovf) == 4, "adc_continuous_evt_cbs_t");
_Static_assert(sizeof(dma_descriptor_t) == 12 && DMA_DESCRIPTOR_BUFFER_MAX_SIZE_4B_ALIGNED == 4092 && ADC_DMA_DESC_ALIGN == 4 && ADC_HAL_DMA_DESC_VALID == 0, "descriptors");
_Static_assert(sizeof(StaticRingbuffer_t) == 112 && RINGBUF_TYPE_BYTEBUF == 2, "ring buffer");
_Static_assert(SOC_ADC_DIGI_DATA_BYTES_PER_CONV == 4 && SOC_ADC_PATT_LEN_MAX == 16 && SOC_ADC_DIGI_MIN_BITWIDTH == 9 && SOC_ADC_DIGI_MAX_BITWIDTH == 12, "readings");
_Static_assert(SOC_ADC_SAMPLE_FREQ_THRES_HIGH == 2000000 && SOC_ADC_SAMPLE_FREQ_THRES_LOW == 20000 && SOC_ADC_CHANNEL_NUM(0) == 8, "rates");
_Static_assert(SOC_ADC_DIG_SUPPORTED_UNIT(0) && !SOC_ADC_DIG_SUPPORTED_UNIT(1) && ADC_DIGI_OUTPUT_FORMAT_TYPE1 == 0, "ADC1");
_Static_assert(ADC_DIGI_CLK_SRC_DEFAULT == 6 && ADC_HAL_CONTINUOUS_READ_MODE == 1 && ESP_PM_APB_FREQ_MAX == 1 && ESP_ERR_TIMEOUT == 0x107 && ADC_MAX_DELAY == 0xffffffff, "constants");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && (MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT | MALLOC_CAP_DMA) == 0x80c && MALLOC_CAP_DEFAULT == 0x1000, "heap");
#if SOC_ADC_ARBITER_SUPPORTED || SOC_ADC_MONITOR_SUPPORTED || SOC_ADC_CALIBRATION_V1_SUPPORTED || SOC_CACHE_INTERNAL_MEM_VIA_L1CACHE || ADC_LL_WORKAROUND_CLEAR_EOF_COUNTER
#error "adc_continuous.blood leaves out what the ESP32 lacks: the arbiter, monitors, hardware calibration and a cache over internal memory"
#endif
