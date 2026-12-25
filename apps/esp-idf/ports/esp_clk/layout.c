/* What esp_clk.blood spells out, checked by the compiler that builds IDF. */
#include "soc/rtc.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"
#include "esp_rom_caps.h"
#include "esp32/rom/rtc.h"

_Static_assert(RTC_SLOW_CLK_CAL_REG == 0x3ff48050 && RTC_CLK_CAL_FRACT == 19 && APB_CLK_FREQ == 80000000, "clocks");
#if !SOC_RTC_MEM_SUPPORTED || ESP_ROM_GET_CLK_FREQ
#error "esp_clk.blood has the ESP32's way only"
#endif
