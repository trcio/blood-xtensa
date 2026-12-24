/* The C types, registers and constants i2c_common.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "driver/gpio.h"
#include "hal/i2c_hal.h"
#include "i2c_private.h"
#include "soc/i2c_periph.h"
#include "soc/i2c_reg.h"
#include "soc/dport_reg.h"
#include "soc/gpio_pins.h"
#include "soc/io_mux_reg.h"
#include "esp_clk_tree.h"
#include "esp_heap_caps.h"

#ifdef CONFIG_PM_ENABLE
#define NAME 16
#else
#define NAME 0
#endif
#define AT(field, offset) _Static_assert(offsetof(i2c_bus_t, field) == (offset), "i2c_bus_t." #field)
AT(port_num, 0); AT(is_lp_i2c, 4); AT(spinlock, 8); AT(hal, 16); AT(clk_src, 20); AT(clk_src_freq_hz, 24); AT(sda_num, 28); AT(scl_num, 32);
AT(pull_up_enable, 36); AT(intr_handle, 40); AT(pm_lock, 44); AT(bus_mode, 48 + NAME);
#ifdef CONFIG_PM_ENABLE
AT(pm_lock_name, 48);
#endif
_Static_assert(sizeof(i2c_bus_t) == 52 + NAME && sizeof(i2c_hal_context_t) == 4, "i2c_bus_t");
_Static_assert(sizeof(i2c_signal_conn_t) == 6 && offsetof(i2c_signal_conn_t, sda_out_sig) == 0 && offsetof(i2c_signal_conn_t, sda_in_sig) == 1 &&
               offsetof(i2c_signal_conn_t, scl_out_sig) == 2 && offsetof(i2c_signal_conn_t, scl_in_sig) == 3, "i2c_signal_conn_t");
_Static_assert(DPORT_PERIP_CLK_EN_REG == 0x3ff000c0 && DPORT_PERIP_RST_EN_REG == 0x3ff000c4, "clock");
_Static_assert(DPORT_I2C_EXT0_CLK_EN == BIT(7) && DPORT_I2C_EXT1_CLK_EN == BIT(18) && DPORT_I2C_EXT0_RST == BIT(7) && DPORT_I2C_EXT1_RST == BIT(18), "clock bits");
_Static_assert(SOC_I2C_NUM == 2 && SOC_HP_I2C_NUM == 2 && GPIO_MATRIX_CONST_ZERO_INPUT == 0x30 && PIN_FUNC_GPIO == 2, "ports and pins");
_Static_assert(I2C_CLK_SRC_APB == 4 && ESP_CLK_TREE_SRC_FREQ_PRECISION_APPROX == 1 && ESP_PM_APB_FREQ_MAX == 1 && ESP_PM_NO_LIGHT_SLEEP == 2, "clock tree and power");
_Static_assert((MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT) == 0x804 && MALLOC_CAP_DEFAULT == 0x1000, "heap");
#if I2C_USE_RETENTION_LINK || SOC_LP_I2C_SUPPORTED || SOC_I2C_SUPPORT_RTC || SOC_PERIPH_CLK_CTRL_SHARED || SOC_RCC_IS_INDEPENDENT || SOC_I2C_SUPPORT_SLEEP_RETENTION
#error "i2c_common.blood leaves out what the ESP32 lacks: register backup for light sleep, the low-power I2C and other clocks"
#endif
