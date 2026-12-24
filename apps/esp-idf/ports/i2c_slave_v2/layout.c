/* The C types, registers and constants i2c_slave_v2.blood spells out, checked by the compiler that builds IDF. The slave
 * device is i2c_slave_v2.c's own, which nothing else sees. */
#include <stddef.h>
#include "driver/gpio.h"
#include "driver/i2c_slave.h"
#include "hal/i2c_hal.h"
#include "i2c_private.h"
#include "soc/i2c_periph.h"
#include "soc/i2c_reg.h"
#include "freertos/ringbuf.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(i2c_bus_t, port_num, 0); AT(i2c_bus_t, spinlock, 8); AT(i2c_bus_t, hal, 16); AT(i2c_bus_t, sda_num, 28); AT(i2c_bus_t, scl_num, 32); AT(i2c_bus_t, pull_up_enable, 36); AT(i2c_bus_t, intr_handle, 40);
AT(i2c_slave_config_t, i2c_port, 0); AT(i2c_slave_config_t, sda_io_num, 4); AT(i2c_slave_config_t, scl_io_num, 8); AT(i2c_slave_config_t, clk_source, 12);
AT(i2c_slave_config_t, send_buf_depth, 16); AT(i2c_slave_config_t, receive_buf_depth, 20); AT(i2c_slave_config_t, slave_addr, 24);
AT(i2c_slave_config_t, addr_bit_len, 28); AT(i2c_slave_config_t, intr_priority, 32); AT(i2c_slave_config_t, flags, 36);
AT(i2c_slave_event_callbacks_t, on_request, 0); AT(i2c_slave_event_callbacks_t, on_receive, 4);
AT(i2c_slave_rx_done_event_data_t, buffer, 0); AT(i2c_slave_rx_done_event_data_t, length, 4);
_Static_assert(sizeof(i2c_signal_conn_t) == 6 && offsetof(i2c_signal_conn_t, irq) == 5, "i2c_signal_conn_t");
_Static_assert(offsetof(i2c_dev_t, status_reg) == 0x08 && offsetof(i2c_dev_t, timeout) == 0x0c && offsetof(i2c_dev_t, slave_addr) == 0x10 && offsetof(i2c_dev_t, fifo_conf) == 0x18 && offsetof(i2c_dev_t, fifo_data) == 0x1c, "registers");
_Static_assert(offsetof(i2c_dev_t, int_clr) == 0x24 && offsetof(i2c_dev_t, int_ena) == 0x28 && offsetof(i2c_dev_t, int_status) == 0x2c && offsetof(i2c_dev_t, sda_hold) == 0x30 && offsetof(i2c_dev_t, sda_sample) == 0x34, "more registers");
_Static_assert(I2C_RXFIFO_CNT_S == 8 && I2C_RXFIFO_CNT_V == 0x3f && I2C_SLAVE_RW == BIT(1) && I2C_TXFIFO_CNT_S == 18 && I2C_TXFIFO_CNT_V == 0x3f && I2C_ADDR_10BIT_EN == BIT(31) && I2C_TIME_OUT_REG_V == 0xfffff, "status and address");
_Static_assert(I2C_RXFIFO_FULL_THRHD_S == 0 && I2C_TXFIFO_EMPTY_THRHD_S == 5 && I2C_NONFIFO_RX_THRES_S == 14, "thresholds");
_Static_assert(I2C_SDA_HOLD_TIME_V == 0x3ff && I2C_SDA_SAMPLE_TIME_V == 0x3ff && I2C_TX_FIFO_RST == BIT(13) && I2C_NONFIFO_EN == BIT(10), "timing and FIFO");
_Static_assert(I2C_LL_SLAVE_EVENT_INTR == 0x883 && I2C_LL_SLAVE_RX_EVENT_INTR == 0x880 && I2C_LL_SLAVE_TX_EVENT_INTR == 2 && I2C_LL_SLAVE_TX_INT == 2 && I2C_LL_INTR_MASK == 0xffff, "interrupts");
_Static_assert(I2C_INTR_SLV_TXFIFO_WM == 2 && I2C_INTR_SLV_RXFIFO_WM == 1 << 11 && I2C_INTR_SLV_COMPLETE == 1 << 7, "interrupt bits");
_Static_assert(SOC_HP_I2C_NUM == 2 && SOC_I2C_FIFO_LEN == 32 && I2C_ADDR_BIT_LEN_7 == 0 && I2C_BUS_MODE_SLAVE == 1, "limits");
_Static_assert(SOC_GPIO_VALID_GPIO_MASK == 0xFF0EFFFFFFULL && GPIO_PIN_COUNT == 40 && RINGBUF_TYPE_BYTEBUF == 2, "pins and ring buffer");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_INTR_FLAG_SHARED == 256 && ESP_INTR_FLAG_IRAM == 1024 && ESP_INTR_FLAG_LOWMED == 14, "heap and interrupt");
#if SOC_I2C_SLAVE_CAN_GET_STRETCH_CAUSE || SOC_I2C_SLAVE_SUPPORT_BROADCAST || I2C_USE_RETENTION_LINK
#error "i2c_slave_v2.blood leaves out what the ESP32's slave lacks: stretching, broadcasts and register backup"
#endif
