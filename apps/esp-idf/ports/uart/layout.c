/* The C types, registers and constants uart.blood spells out, checked by the compiler that builds IDF. The driver's own
 * structs, uart_obj_t and uart_context_t, are uart.c's, which nothing else sees. */
#include <stddef.h>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "driver/uart_select.h"
#include "hal/uart_hal.h"
#include "soc/uart_periph.h"
#include "soc/uart_reg.h"
#include "soc/dport_reg.h"
#include "soc/gpio_pins.h"
#include "soc/io_mux_reg.h"
#include "esp_heap_caps.h"
#include "esp_intr_alloc.h"
#include "esp_clk_tree.h"
#include "esp_pm.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/ringbuf.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(uart_config_t, baud_rate, 0); AT(uart_config_t, data_bits, 4); AT(uart_config_t, parity, 8); AT(uart_config_t, stop_bits, 12);
AT(uart_config_t, flow_ctrl, 16); AT(uart_config_t, rx_flow_ctrl_thresh, 20); AT(uart_config_t, source_clk, 24); AT(uart_config_t, flags, 28);
AT(uart_intr_config_t, intr_enable_mask, 0); AT(uart_intr_config_t, rx_timeout_thresh, 4); AT(uart_intr_config_t, txfifo_empty_intr_thresh, 5);
AT(uart_intr_config_t, rxfifo_full_thresh, 6);
AT(uart_event_t, type, 0); AT(uart_event_t, size, 4); AT(uart_event_t, timeout_flag, 8);
AT(uart_at_cmd_t, cmd_char, 0); AT(uart_at_cmd_t, char_num, 1); AT(uart_at_cmd_t, gap_tout, 4); AT(uart_at_cmd_t, pre_idle, 8); AT(uart_at_cmd_t, post_idle, 12);
AT(uart_sw_flowctrl_t, xon_char, 0); AT(uart_sw_flowctrl_t, xoff_char, 1); AT(uart_sw_flowctrl_t, xon_thrd, 2); AT(uart_sw_flowctrl_t, xoff_thrd, 3);
_Static_assert(sizeof(uart_event_t) == 12 && sizeof(uart_at_cmd_t) == 16 && sizeof(uart_sw_flowctrl_t) == 4 && sizeof(uart_hal_context_t) == 4, "sizes");
_Static_assert(UART_DATA == 0 && UART_BREAK == 1 && UART_BUFFER_FULL == 2 && UART_FIFO_OVF == 3 && UART_FRAME_ERR == 4 && UART_PARITY_ERR == 5 && UART_DATA_BREAK == 6 && UART_PATTERN_DET == 7 && UART_EVENT_MAX == 8, "events");
_Static_assert(UART_SELECT_READ_NOTIF == 0 && UART_SELECT_WRITE_NOTIF == 1 && UART_SELECT_ERROR_NOTIF == 2, "select");
_Static_assert(UART_MODE_UART == 0 && UART_MODE_RS485_HALF_DUPLEX == 1 && UART_MODE_RS485_COLLISION_DETECT == 3 && UART_MODE_RS485_APP_CTRL == 4, "modes");
_Static_assert(UART_NUM_MAX == 3 && SOC_UART_HP_NUM == 3 && SOC_UART_FIFO_LEN == 128 && UART_DATA_BITS_MAX == 4 && UART_STOP_BITS_MAX == 4 && UART_HW_FLOWCTRL_MAX == 4, "limits");
_Static_assert(REG_UART_BASE(0) == 0x3ff40000 && REG_UART_BASE(1) == 0x3ff50000 && REG_UART_BASE(2) == 0x3ff6e000, "bases");
_Static_assert(UART_INT_RAW_REG(0) == REG_UART_BASE(0) + 0x04 && UART_INT_ST_REG(0) == REG_UART_BASE(0) + 0x08 && UART_INT_ENA_REG(0) == REG_UART_BASE(0) + 0x0c && UART_INT_CLR_REG(0) == REG_UART_BASE(0) + 0x10, "interrupt registers");
_Static_assert(UART_CLKDIV_REG(0) == REG_UART_BASE(0) + 0x14 && UART_STATUS_REG(0) == REG_UART_BASE(0) + 0x1c && UART_CONF0_REG(0) == REG_UART_BASE(0) + 0x20 && UART_CONF1_REG(0) == REG_UART_BASE(0) + 0x24, "registers");
_Static_assert(UART_AT_CMD_CHAR_REG(0) == REG_UART_BASE(0) + 0x54 && UART_MEM_RX_STATUS_REG(0) == REG_UART_BASE(0) + 0x60, "more registers");
_Static_assert(UART_CLKDIV_V == 0xfffff && UART_CLKDIV_S == 0 && UART_CLKDIV_FRAG_V == 15 && UART_CLKDIV_FRAG_S == 20, "divider");
_Static_assert(UART_RXFIFO_CNT_V == 0xff && UART_RXFIFO_CNT_S == 0 && UART_TXFIFO_CNT_V == 0xff && UART_TXFIFO_CNT_S == 16 && UART_ST_UTX_OUT_V == 15 && UART_ST_UTX_OUT_S == 24, "status");
_Static_assert(UART_SW_RTS == BIT(6) && UART_TICK_REF_ALWAYS_ON == BIT(27) && UART_RX_TOUT_EN == BIT(31) && UART_RX_TOUT_THRHD_S == 24 && UART_RX_TOUT_THRHD_V == 0x7f, "conf");
_Static_assert(UART_AT_CMD_CHAR_S == 0 && UART_AT_CMD_CHAR_V == 0xff && UART_CHAR_NUM_S == 8 && UART_CHAR_NUM_V == 0xff, "pattern");
_Static_assert(UART_RX_GAP_TOUT_V == 0xffffff && UART_POST_IDLE_NUM_V == 0xffffff && UART_PRE_IDLE_NUM_V == 0xffffff && UART_TX_IDLE_NUM_V == 0x3ff, "most idle");
_Static_assert(UART_RXFIFO_FULL_THRHD_V == 0x7f && UART_TXFIFO_EMPTY_THRHD_V == 0x7f && UART_ACTIVE_THRESHOLD_V == 0x3ff && UART_LL_MIN_WAKEUP_THRESH == 3, "most threshold");
_Static_assert(UART_INTR_RXFIFO_FULL == 1 && UART_INTR_TXFIFO_EMPTY == 2 && UART_INTR_PARITY_ERR == 4 && UART_INTR_FRAM_ERR == 8 && UART_INTR_RXFIFO_OVF == 16 && UART_INTR_BRK_DET == 128 && UART_INTR_RXFIFO_TOUT == 256, "interrupts");
_Static_assert(UART_INTR_TX_BRK_DONE == 1 << 12 && UART_INTR_TX_BRK_IDLE == 1 << 13 && UART_INTR_TX_DONE == 1 << 14 && UART_INTR_RS485_PARITY_ERR == 1 << 15 && UART_INTR_RS485_FRM_ERR == 1 << 16 && UART_INTR_RS485_CLASH == 1 << 17 && UART_INTR_CMD_CHAR_DET == 1 << 18 && UART_LL_INTR_MASK == 0x7ffff, "more interrupts");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_UART_CLK_EN == BIT(2) && DPORT_UART1_CLK_EN == BIT(5) && DPORT_UART2_CLK_EN == BIT(23), "clock");
_Static_assert(DPORT_UART_RST == BIT(2) && DPORT_UART1_RST == BIT(5) && DPORT_UART2_RST == BIT(23), "reset");
_Static_assert(UART_SCLK_APB == 4 && UART_SCLK_REF_TICK == 11 && UART_SCLK_DEFAULT == 4 && ESP_CLK_TREE_SRC_FREQ_PRECISION_CACHED == 0 && ESP_CLK_TREE_SRC_FREQ_PRECISION_EXACT == 2, "clock sources");
_Static_assert(sizeof(uart_signal_conn_t) == 20 && offsetof(uart_signal_conn_t, irq) == 16 && sizeof(uart_periph_sig_t) == 4, "uart_signal_conn_t");
_Static_assert(SOC_UART_TX_PIN_IDX == 0 && SOC_UART_RX_PIN_IDX == 1 && SOC_UART_RTS_PIN_IDX == 2 && SOC_UART_CTS_PIN_IDX == 3, "pins");
_Static_assert(GPIO_MATRIX_CONST_ONE_INPUT == 0x38 && GPIO_MATRIX_CONST_ZERO_INPUT == 0x30 && PIN_FUNC_GPIO == 2, "matrix");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xFF0EFFFFFFULL && SOC_GPIO_VALID_OUTPUT_GPIO_MASK == 0x030EFFFFFFULL && GPIO_PIN_COUNT == 40, "valid pins");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_INTR_FLAG_IRAM == 1024 && ESP_PM_APB_FREQ_MAX == 1 && ESP_ERR_TIMEOUT == 0x107, "heap, interrupt, power, errors");
_Static_assert(queueQUEUE_TYPE_BINARY_SEMAPHORE == 3 && queueQUEUE_TYPE_MUTEX == 1 && RINGBUF_TYPE_NOSPLIT == 0 && RINGBUF_TYPE_BYTEBUF == 2, "queues and ring buffers");
#if SOC_UART_LP_NUM >= 1 || SOC_UART_SUPPORT_WAKEUP_INT || SOC_UART_SUPPORT_SLEEP_RETENTION || SOC_UART_SUPPORT_RTC_CLK || SOC_PERIPH_CLK_CTRL_SHARED || SOC_RCC_IS_INDEPENDENT || CONFIG_PM_POWER_DOWN_PERIPHERAL_IN_LIGHT_SLEEP
#error "uart.blood leaves out what the ESP32 lacks: the low-power UART, wake-up interrupts, register backup and other clocks"
#endif
