/* What chip_info.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_chip_info.h"
#include "soc/efuse_reg.h"

_Static_assert(EFUSE_BLK0_RDATA3_REG == 0x3ff5a00c && EFUSE_RD_DISABLE_APP_CPU_S == 0 && EFUSE_RD_DISABLE_BT_S == 1, "eFuses");
_Static_assert(EFUSE_RD_CHIP_PACKAGE_4BIT_S == 2 && EFUSE_RD_CHIP_PACKAGE_S == 9 && EFUSE_RD_CHIP_PACKAGE_V == 7, "the package");
_Static_assert(EFUSE_RD_CHIP_VER_PKG_ESP32D2WDQ5 == 2 && EFUSE_RD_CHIP_VER_PKG_ESP32U4WDH == 4 && EFUSE_RD_CHIP_VER_PKG_ESP32PICOD4 == 5, "with flash");
_Static_assert(EFUSE_RD_CHIP_VER_PKG_ESP32PICOV302 == 6 && EFUSE_RD_CHIP_VER_PKG_ESP32D0WDR2V3 == 7, "with PSRAM");
_Static_assert(CHIP_ESP32 == 1 && CHIP_FEATURE_EMB_FLASH == 1 && CHIP_FEATURE_WIFI_BGN == 2 && CHIP_FEATURE_BLE == 0x10, "features");
_Static_assert(CHIP_FEATURE_BT == 0x20 && CHIP_FEATURE_EMB_PSRAM == 0x80, "features");
_Static_assert(sizeof(esp_chip_info_t) == 12 && offsetof(esp_chip_info_t, features) == 4, "esp_chip_info_t");
_Static_assert(offsetof(esp_chip_info_t, revision) == 8 && offsetof(esp_chip_info_t, cores) == 10, "esp_chip_info_t");
_Static_assert(sizeof(((esp_chip_info_t *)0)->revision) == 2 && sizeof(((esp_chip_info_t *)0)->cores) == 1, "esp_chip_info_t");
