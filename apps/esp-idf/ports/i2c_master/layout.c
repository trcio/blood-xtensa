/* The C types, registers and constants i2c_master.blood spells out, checked by the compiler that builds IDF. The master
 * bus, the device and their operations are i2c_master.c's own, which nothing else sees. */
#include <stddef.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "hal/i2c_hal.h"
#include "i2c_private.h"
#include "soc/i2c_periph.h"
#include "soc/i2c_reg.h"
#include "soc/dport_reg.h"

#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
AT(i2c_bus_t, port_num, 0); AT(i2c_bus_t, spinlock, 8); AT(i2c_bus_t, hal, 16); AT(i2c_bus_t, clk_src, 20); AT(i2c_bus_t, clk_src_freq_hz, 24);
AT(i2c_bus_t, sda_num, 28); AT(i2c_bus_t, scl_num, 32); AT(i2c_bus_t, pull_up_enable, 36); AT(i2c_bus_t, intr_handle, 40); AT(i2c_bus_t, pm_lock, 44);
AT(i2c_bus_t, bus_mode, 48 + NAME);
AT(i2c_master_bus_config_t, i2c_port, 0); AT(i2c_master_bus_config_t, sda_io_num, 4); AT(i2c_master_bus_config_t, scl_io_num, 8);
AT(i2c_master_bus_config_t, clk_source, 12); AT(i2c_master_bus_config_t, glitch_ignore_cnt, 16); AT(i2c_master_bus_config_t, intr_priority, 20);
AT(i2c_master_bus_config_t, trans_queue_depth, 24); AT(i2c_master_bus_config_t, flags, 28);
AT(i2c_device_config_t, dev_addr_length, 0); AT(i2c_device_config_t, device_address, 4); AT(i2c_device_config_t, scl_speed_hz, 8);
AT(i2c_device_config_t, scl_wait_us, 12); AT(i2c_device_config_t, flags, 16);
AT(i2c_operation_job_t, command, 0); AT(i2c_operation_job_t, write.ack_check, 4); AT(i2c_operation_job_t, write.data, 8); AT(i2c_operation_job_t, write.total_bytes, 12);
AT(i2c_operation_job_t, read.ack_value, 4); AT(i2c_operation_job_t, read.data, 8); AT(i2c_operation_job_t, read.total_bytes, 12);
_Static_assert(sizeof(i2c_operation_job_t) == 16 && sizeof(((i2c_operation_job_t *)0)->read.ack_value) == 1, "i2c_operation_job_t");
AT(i2c_master_transmit_multi_buffer_info_t, write_buffer, 0); AT(i2c_master_transmit_multi_buffer_info_t, buffer_size, 4);
_Static_assert(sizeof(i2c_master_transmit_multi_buffer_info_t) == 8 && sizeof(i2c_master_event_data_t) == 4, "arguments");
_Static_assert(sizeof(i2c_hal_timing_config_t) <= 64, "room for the timing");
_Static_assert(sizeof(i2c_signal_conn_t) == 6 && offsetof(i2c_signal_conn_t, irq) == 5, "i2c_signal_conn_t");
_Static_assert(I2C_STATUS_READ == 0 && I2C_STATUS_WRITE == 1 && I2C_STATUS_START == 2 && I2C_STATUS_STOP == 3 && I2C_STATUS_IDLE == 4 && I2C_STATUS_ACK_ERROR == 5 && I2C_STATUS_DONE == 6 && I2C_STATUS_TIMEOUT == 7, "status");
_Static_assert(I2C_EVENT_ALIVE == 0 && I2C_EVENT_DONE == 1 && I2C_EVENT_NACK == 2 && I2C_EVENT_TIMEOUT == 3, "events");
_Static_assert(I2C_MASTER_CMD_START == 0 && I2C_MASTER_CMD_WRITE == 1 && I2C_MASTER_CMD_READ == 2 && I2C_MASTER_CMD_STOP == 3, "commands");
_Static_assert(I2C_LL_CMD_RESTART == 0 && I2C_LL_CMD_WRITE == 1 && I2C_LL_CMD_READ == 2 && I2C_LL_CMD_STOP == 3 && I2C_LL_CMD_END == 4, "hardware commands");
_Static_assert(I2C_ADDR_BIT_LEN_7 == 0 && I2C_ADDR_BIT_LEN_10 == 1 && I2C_ACK_VAL == 0 && I2C_NACK_VAL == 1 && I2C_DEVICE_ADDRESS_NOT_USED == 0xffff && I2C_BUS_MODE_MASTER == 0, "addresses");
/* gcc folds no bitfield in a _Static_assert, so i2c_ll_hw_cmd_t's bits are for the tests to prove. */
_Static_assert(I2C_COMD0_REG(0) == 0x3ff53058 && I2C_COMD1_REG(0) == 0x3ff5305c && sizeof(i2c_ll_hw_cmd_t) == 4 && offsetof(i2c_dev_t, command) == 0x58, "command registers");
_Static_assert(offsetof(i2c_dev_t, ctr) == 0x04 && offsetof(i2c_dev_t, status_reg) == 0x08 && offsetof(i2c_dev_t, fifo_conf) == 0x18 && offsetof(i2c_dev_t, fifo_data) == 0x1c, "registers");
_Static_assert(offsetof(i2c_dev_t, int_clr) == 0x24 && offsetof(i2c_dev_t, int_ena) == 0x28 && offsetof(i2c_dev_t, int_status) == 0x2c && offsetof(i2c_dev_t, scl_filter_cfg) == 0x50 && offsetof(i2c_dev_t, sda_filter_cfg) == 0x54, "more registers");
_Static_assert(I2C_BUS_BUSY == BIT(4) && I2C_NONFIFO_EN == BIT(10) && I2C_RX_FIFO_RST == BIT(12) && I2C_TX_FIFO_RST == BIT(13), "bits");
_Static_assert(I2C_SCL_FILTER_EN == BIT(3) && I2C_SCL_FILTER_THRES_V == 7 && I2C_SDA_FILTER_EN == BIT(3) && I2C_SDA_FILTER_THRES_V == 7, "filter");
_Static_assert(I2C_LL_MASTER_EVENT_INTR == 0x5a8 && I2C_LL_INTR_NACK == 1 << 10 && I2C_LL_INTR_TIMEOUT == 1 << 8 && I2C_LL_INTR_MST_COMPLETE == 1 << 7 && I2C_LL_INTR_ARBITRATION == 1 << 5 && I2C_LL_INTR_END_DETECT == 1 << 3 && I2C_LL_INTR_MASK == 0xffff, "interrupts");
_Static_assert(DPORT_PERIP_RST_EN_REG == 0x3ff000c4 && DPORT_I2C_EXT0_RST == BIT(7) && DPORT_I2C_EXT1_RST == BIT(18), "reset");
_Static_assert(SOC_I2C_NUM == 2 && SOC_I2C_FIFO_LEN == 32 && SOC_I2C_CMD_REG_NUM == 16 && I2C_LL_SCL_WAIT_US_VAL_DEFAULT == 2000, "limits");
_Static_assert(GPIO_MODE_OUTPUT_OD == 6 && GPIO_MODE_INPUT_OUTPUT_OD == 7 && SOC_GPIO_VALID_GPIO_MASK == 0xFF0EFFFFFFULL && GPIO_PIN_COUNT == 40, "pins");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000 && ESP_ERR_TIMEOUT == 0x107, "heap and errors");
_Static_assert(ESP_INTR_FLAG_SHARED == 256 && ESP_INTR_FLAG_IRAM == 1024 && ESP_INTR_FLAG_LOWMED == 14 && queueQUEUE_TYPE_BINARY_SEMAPHORE == 3 && queueQUEUE_TYPE_BASE == 0, "interrupt flags and queues");
#if !SOC_I2C_STOP_INDEPENDENT || !SOC_I2C_SUPPORT_10BIT_ADDR || SOC_I2C_SUPPORT_HW_CLR_BUS || SOC_I2C_SUPPORT_HW_FSM_RST || I2C_USE_RETENTION_LINK || SOC_LP_I2C_SUPPORTED || SOC_PERIPH_CLK_CTRL_SHARED || SOC_RCC_IS_INDEPENDENT
#error "i2c_master.blood is the ESP32's master: a stop of its own, ten-bit addresses, and a bus cleared and reset by software"
#endif
