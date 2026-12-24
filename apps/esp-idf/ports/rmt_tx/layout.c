/* The C types, registers and constants rmt_tx.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/rmt_tx.h"
#include "src/rmt_private.h"
#include "hal/rmt_ll.h"
#include "soc/rmt_reg.h"
#include "soc/rmt_periph.h"
#include "soc/gpio_reg.h"
#include "soc/io_mux_reg.h"
#include "esp_memory_utils.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(rmt_group_t, group_id, 0); AT(rmt_group_t, spinlock, 4); AT(rmt_group_t, hal, 12); AT(rmt_group_t, resolution_hz, 20);
AT(rmt_group_t, occupy_mask, 24); AT(rmt_group_t, tx_channels, 28);
AT(rmt_channel_t, channel_id, 0); AT(rmt_channel_t, gpio_num, 4); AT(rmt_channel_t, channel_mask, 8); AT(rmt_channel_t, mem_block_num, 12);
AT(rmt_channel_t, group, 16); AT(rmt_channel_t, spinlock, 20); AT(rmt_channel_t, resolution_hz, 28); AT(rmt_channel_t, intr, 32);
AT(rmt_channel_t, fsm, 36); AT(rmt_channel_t, direction, 40); AT(rmt_channel_t, hw_mem_base, 44); AT(rmt_channel_t, pm_lock, 52);
AT(rmt_channel_t, del, 56 + NAME); AT(rmt_channel_t, set_carrier_action, 60 + NAME); AT(rmt_channel_t, enable, 64 + NAME); AT(rmt_channel_t, disable, 68 + NAME);
#define TX(field, offset) AT(rmt_tx_channel_t, field, 72 + NAME + offset)
TX(mem_off, 8); TX(mem_end, 12); TX(ping_pong_symbols, 16); TX(queue_size, 20); TX(num_trans_inflight, 24); TX(trans_queues, 28);
TX(cur_trans, 40); TX(user_data, 44); TX(on_trans_done, 48); TX(trans_desc_pool, 60);
_Static_assert(sizeof(rmt_tx_channel_t) == 132 + NAME, "rmt_tx_channel_t");
AT(rmt_tx_trans_desc_t, encoder, 0); AT(rmt_tx_trans_desc_t, payload, 4); AT(rmt_tx_trans_desc_t, payload_bytes, 8); AT(rmt_tx_trans_desc_t, loop_count, 12);
AT(rmt_tx_trans_desc_t, remain_loop_count, 16); AT(rmt_tx_trans_desc_t, transmitted_symbol_num, 20); AT(rmt_tx_trans_desc_t, flags, 24);
_Static_assert(sizeof(rmt_tx_trans_desc_t) == 28, "rmt_tx_trans_desc_t");
AT(rmt_tx_channel_config_t, gpio_num, 0); AT(rmt_tx_channel_config_t, clk_src, 4); AT(rmt_tx_channel_config_t, resolution_hz, 8);
AT(rmt_tx_channel_config_t, mem_block_symbols, 12); AT(rmt_tx_channel_config_t, trans_queue_depth, 16); AT(rmt_tx_channel_config_t, intr_priority, 20);
AT(rmt_tx_channel_config_t, flags, 24);
AT(rmt_transmit_config_t, loop_count, 0); AT(rmt_transmit_config_t, flags, 4);
AT(rmt_carrier_config_t, frequency_hz, 0); AT(rmt_carrier_config_t, duty_cycle, 4); AT(rmt_carrier_config_t, flags, 8);
AT(rmt_encoder_t, encode, 0);
_Static_assert(sizeof(rmt_tx_done_event_data_t) == 4 && offsetof(rmt_tx_event_callbacks_t, on_trans_done) == 0 && sizeof(rmt_encode_state_t) == 4, "events");
_Static_assert(RMT_TX_QUEUE_READY == 0 && RMT_TX_QUEUE_PROGRESS == 1 && RMT_TX_QUEUE_COMPLETE == 2 && RMT_TX_QUEUE_MAX == 3, "queues");
_Static_assert(RMT_FSM_INIT == 0 && RMT_FSM_ENABLE == 1 && RMT_FSM_RUN == 2 && RMT_FSM_WAIT == 3 && RMT_CHANNEL_DIRECTION_TX == 0, "states");
_Static_assert(RMT_ENCODING_COMPLETE == 1 && RMT_ENCODING_MEM_FULL == 2, "encoder states");
_Static_assert(RMT_CH0CONF0_REG == 0x3ff56020 && RMT_CH1CONF0_REG == 0x3ff56028 && RMT_CH0CONF1_REG == 0x3ff56024, "config registers");
_Static_assert(RMT_INT_RAW_REG == 0x3ff560a0 && RMT_INT_ST_REG == 0x3ff560a4 && RMT_INT_ENA_REG == 0x3ff560a8 && RMT_INT_CLR_REG == 0x3ff560ac, "interrupt registers");
_Static_assert(RMT_CH0CARRIER_DUTY_REG == 0x3ff560b0 && RMT_CH1CARRIER_DUTY_REG == 0x3ff560b4 && RMT_CH0_TX_LIM_REG == 0x3ff560d0 && RMT_CH1_TX_LIM_REG == 0x3ff560d4 && RMT_APB_CONF_REG == 0x3ff560f0, "other registers");
_Static_assert(RMT_MEM_SIZE_CH0_M == 0xf << 24 && RMT_CARRIER_EN_CH0 == BIT(28) && RMT_CARRIER_OUT_LV_CH0 == BIT(29), "conf0");
_Static_assert(RMT_TX_START_CH0 == BIT(0) && RMT_MEM_RD_RST_CH0 == BIT(3) && RMT_APB_MEM_RST_CH0 == BIT(4) && RMT_TX_CONTI_MODE_CH0 == BIT(6), "conf1");
_Static_assert(RMT_IDLE_OUT_LV_CH0 == BIT(18) && RMT_IDLE_OUT_EN_CH0 == BIT(19), "conf1, idle");
_Static_assert(RMT_CARRIER_HIGH_CH0_S == 16 && RMT_CARRIER_LOW_CH0_S == 0 && RMT_TX_LIM_CH0 == 0x1ff && RMT_MEM_TX_WRAP_EN == BIT(1), "carrier, limit and wrap");
_Static_assert(RMT_LL_EVENT_TX_DONE(5) == 1 << 15 && RMT_LL_EVENT_TX_THRES(5) == 1 << 29, "events");
_Static_assert(RMT_CHANNEL_MEM(1) == 0x3ff56900 && SOC_RMT_MEM_WORDS_PER_CHANNEL == 64 && SOC_RMT_TX_CANDIDATES_PER_GROUP == 8 && SOC_RMT_GROUPS == 1, "memory");
_Static_assert(offsetof(rmt_signal_conn_t, groups[0].channels[1].tx_sig) == 12 && offsetof(rmt_signal_conn_t, groups[0].irq) == 0, "signals");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_ERR_TIMEOUT == 0x107, "heap and errors");
_Static_assert(RMT_ALLOW_INTR_PRIORITY_MASK == 14 && PIN_FUNC_GPIO == 2 && FUN_IE == 512 && DR_REG_IO_MUX_BASE == 0x3ff49000 && GPIO_PIN0_REG == 0x3ff44088 && GPIO_PIN0_PAD_DRIVER_S == 2, "pins");
_Static_assert(SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x030EFFFFFFULL && GPIO_PIN_COUNT == 40, "valid pins");
#if SOC_RMT_SUPPORT_DMA || SOC_RMT_SUPPORT_TX_LOOP_COUNT || SOC_RMT_SUPPORT_TX_SYNCHRO || SOC_RMT_SUPPORT_TX_ASYNC_STOP || SOC_RMT_SUPPORT_SLEEP_RETENTION || SOC_RMT_SUPPORT_TX_CARRIER_DATA_ONLY
#error "rmt_tx.blood leaves out what the ESP32's RMT lacks: DMA, counted loops, synchronized channels, a stop command, register backup and a constant carrier"
#endif
