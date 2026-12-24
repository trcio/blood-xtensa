/* The C types, registers and constants rmt_rx.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/rmt_rx.h"
#include "src/rmt_private.h"
#include "hal/rmt_ll.h"
#include "soc/rmt_reg.h"
#include "soc/rmt_periph.h"
#include "soc/gpio_reg.h"
#include "soc/gpio_pins.h"
#include "soc/io_mux_reg.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(rmt_group_t, group_id, 0); AT(rmt_group_t, spinlock, 4); AT(rmt_group_t, hal, 12); AT(rmt_group_t, occupy_mask, 24); AT(rmt_group_t, rx_channels, 60);
AT(rmt_channel_t, channel_id, 0); AT(rmt_channel_t, gpio_num, 4); AT(rmt_channel_t, channel_mask, 8); AT(rmt_channel_t, mem_block_num, 12);
AT(rmt_channel_t, group, 16); AT(rmt_channel_t, spinlock, 20); AT(rmt_channel_t, resolution_hz, 28); AT(rmt_channel_t, intr, 32);
AT(rmt_channel_t, fsm, 36); AT(rmt_channel_t, direction, 40); AT(rmt_channel_t, hw_mem_base, 44); AT(rmt_channel_t, pm_lock, 52);
AT(rmt_channel_t, del, 56 + NAME); AT(rmt_channel_t, set_carrier_action, 60 + NAME); AT(rmt_channel_t, enable, 64 + NAME); AT(rmt_channel_t, disable, 68 + NAME);
#define RX(field, offset) AT(rmt_rx_channel_t, field, 72 + NAME + offset)
RX(filter_clock_resolution_hz, 0); RX(mem_off, 4); RX(ping_pong_symbols, 8); RX(on_recv_done, 12); RX(user_data, 16);
RX(trans_desc.buffer, 20); RX(trans_desc.buffer_size, 24); RX(trans_desc.received_symbol_num, 28); RX(trans_desc.copy_dest_off, 32);
RX(trans_desc.dma_desc_index, 36); RX(trans_desc.flags, 40);
_Static_assert(sizeof(rmt_rx_channel_t) == 132 + NAME, "rmt_rx_channel_t");
AT(rmt_rx_channel_config_t, gpio_num, 0); AT(rmt_rx_channel_config_t, clk_src, 4); AT(rmt_rx_channel_config_t, resolution_hz, 8);
AT(rmt_rx_channel_config_t, mem_block_symbols, 12); AT(rmt_rx_channel_config_t, intr_priority, 16); AT(rmt_rx_channel_config_t, flags, 20);
AT(rmt_receive_config_t, signal_range_min_ns, 0); AT(rmt_receive_config_t, signal_range_max_ns, 4); AT(rmt_receive_config_t, flags, 8);
AT(rmt_rx_done_event_data_t, received_symbols, 0); AT(rmt_rx_done_event_data_t, num_symbols, 4); AT(rmt_rx_done_event_data_t, flags, 8);
_Static_assert(sizeof(rmt_rx_done_event_data_t) == 12 && offsetof(rmt_rx_event_callbacks_t, on_recv_done) == 0, "events");
_Static_assert(RMT_FSM_INIT == 0 && RMT_FSM_ENABLE == 1 && RMT_FSM_RUN == 2 && RMT_FSM_WAIT == 3 && RMT_CHANNEL_DIRECTION_RX == 1, "states");
_Static_assert(RMT_CH0CONF0_REG == 0x3ff56020 && RMT_CH1CONF0_REG == 0x3ff56028 && RMT_CH0CONF1_REG == 0x3ff56024 && RMT_CH0STATUS_REG == 0x3ff56060 && RMT_CH1STATUS_REG == 0x3ff56064, "channel registers");
_Static_assert(RMT_INT_RAW_REG == 0x3ff560a0 && RMT_INT_ST_REG == 0x3ff560a4 && RMT_INT_ENA_REG == 0x3ff560a8 && RMT_INT_CLR_REG == 0x3ff560ac, "interrupt registers");
_Static_assert(RMT_IDLE_THRES_CH0_M == 0xffff << 8 && RMT_MEM_SIZE_CH0_M == 0xf << 24, "conf0");
_Static_assert(RMT_RX_EN_CH0 == BIT(1) && RMT_MEM_WR_RST_CH0 == BIT(2) && RMT_APB_MEM_RST_CH0 == BIT(4) && RMT_MEM_OWNER_CH0 == BIT(5), "conf1");
_Static_assert(RMT_RX_FILTER_EN_CH0 == BIT(7) && RMT_RX_FILTER_THRES_CH0_M == 0xff << 8, "conf1, filter");
_Static_assert(RMT_LL_EVENT_RX_DONE(5) == 1 << 16 && RMT_LL_EVENT_RX_ERROR(5) == 1 << 17 && RMT_LL_EVENT_RX_MASK(5) == 1 << 16, "events");
_Static_assert(RMT_LL_MAX_FILTER_VALUE == 255 && RMT_LL_MAX_IDLE_VALUE == 65535 && RMT_LL_MEM_OWNER_SW == 0 && RMT_LL_MEM_OWNER_HW == 1, "limits");
_Static_assert(RMT_CHANNEL_MEM(1) == 0x3ff56900 && SOC_RMT_MEM_WORDS_PER_CHANNEL == 64 && SOC_RMT_RX_CANDIDATES_PER_GROUP == 8 && RMT_RX_CHANNEL_OFFSET_IN_GROUP == 0 && SOC_RMT_GROUPS == 1, "memory");
_Static_assert(offsetof(rmt_signal_conn_t, groups[0].channels[1].rx_sig) == 16 && offsetof(rmt_signal_conn_t, groups[0].irq) == 0, "signals");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
_Static_assert(SOC_MOD_CLK_APB == 4 && ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0, "clock");
_Static_assert(RMT_ALLOW_INTR_PRIORITY_MASK == 14 && PIN_FUNC_GPIO == 2 && GPIO_MATRIX_CONST_ZERO_INPUT == 0x30, "pins");
_Static_assert(GPIO_ENABLE_W1TS_REG == 0x3ff44024 && GPIO_ENABLE1_W1TS_REG == 0x3ff44030, "GPIO registers");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xFF0EFFFFFFULL && GPIO_PIN_COUNT == 40, "valid pins");
#if SOC_RMT_SUPPORT_DMA || SOC_RMT_SUPPORT_RX_PINGPONG || SOC_RMT_SUPPORT_RX_DEMODULATION || SOC_RMT_SUPPORT_SLEEP_RETENTION
#error "rmt_rx.blood leaves out what the ESP32's RMT lacks: DMA, frames longer than its memory, demodulation and register backup"
#endif
