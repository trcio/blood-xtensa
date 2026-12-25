/* What phy_init.blood takes from C, checked by the compiler that builds IDF. */
#include <stddef.h>
#include <string.h>
#include <sys/lock.h>
#include "esp_partition.h"
#include "esp_phy_init.h"
#include "esp_private/phy.h"
#include "esp_private/periph_ctrl.h"
#include "esp_rom_sys.h"
#include "esp_system.h"
#include "nvs.h"
#include "phy_init_data.h"
#include "soc/dport_reg.h"
#include "soc/rtc_cntl_reg.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
IS(sizeof(esp_phy_init_data_t), 128); IS(PHY_INIT_MAGIC_LEN, 8); IS(sizeof(PHY_INIT_MAGIC), 8); IS(PHY_TX_POWER_OFFSET, 44); IS(PHY_TX_POWER_NUM, 5);
IS(PHY_TX_POWER_LOWEST, CONFIG_ESP_PHY_MAX_TX_POWER * 4 > 52 ? 52 : CONFIG_ESP_PHY_MAX_TX_POWER * 4);
IS(sizeof(esp_phy_calibration_data_t), 1904); AT(esp_phy_calibration_data_t, mac, 4); IS(PHY_RF_CAL_NONE, 1); IS(PHY_RF_CAL_FULL, 2);
IS(ESP_CAL_DATA_CHECK_FAIL, 1); IS(PHY_MODEM_WIFI, 1); IS(PHY_MODEM_BT, 2); IS(PHY_MODEM_IEEE802154, 4); IS(PHY_MODEM_MAX, 5); IS(sizeof(_lock_t), 4);
AT(esp_partition_t, address, 12); AT(esp_partition_t, size, 16); IS(ESP_PARTITION_TYPE_DATA, 1); IS(ESP_PARTITION_SUBTYPE_DATA_PHY, 1);
IS(ESP_ERR_NVS_NOT_INITIALIZED, 0x1101); IS(ESP_ERR_INVALID_SIZE, 0x104); IS(NVS_READONLY, 0); IS(NVS_READWRITE, 1); IS(sizeof(nvs_handle_t), 4);
IS(RESET_REASON_CORE_DEEP_SLEEP, 5); IS(ESP_RST_BROWNOUT, 9);
IS(RTC_CNTL_DIG_PWC_REG, 0x3FF48084); IS(RTC_CNTL_WIFI_FORCE_PD, 1 << 17); IS(RTC_CNTL_DIG_ISO_REG, 0x3FF48088); IS(RTC_CNTL_WIFI_FORCE_ISO, 1 << 28);
IS(DPORT_CORE_RST_EN_REG, 0x3FF000D0); IS(MODEM_RESET_FIELD_WHEN_PU, 0x21D);
#if CONFIG_ESP_PHY_MULTIPLE_INIT_DATA_BIN
IS(PHY_SUPPORT_MULTIPLE_BIN_OFFSET, 125); IS(PHY_INIT_DATA_TYPE_OFFSET, 126); IS(PHY_CRC_ALGORITHM, 1); IS(PHY_COUNTRY_CODE_LEN, 2);
AT(phy_control_info_data_t, control_info_checksum, 0); AT(phy_control_info_data_t, multiple_bin_checksum, 4); AT(phy_control_info_data_t, check_algorithm, 8);
AT(phy_control_info_data_t, number, 10); IS(sizeof(phy_control_info_data_t), 32); IS(ESP_PHY_INIT_DATA_TYPE_DEFAULT, 0); IS(ESP_PHY_INIT_DATA_TYPE_SRRC, 1);
IS(ESP_PHY_INIT_DATA_TYPE_FCC, 2); IS(ESP_PHY_INIT_DATA_TYPE_CE, 3); IS(ESP_PHY_INIT_DATA_TYPE_NCC, 4); IS(ESP_PHY_INIT_DATA_TYPE_KCC, 5);
IS(ESP_PHY_INIT_DATA_TYPE_MIC, 6); IS(ESP_PHY_INIT_DATA_TYPE_IC, 7); IS(ESP_PHY_INIT_DATA_TYPE_ACMA, 8); IS(ESP_PHY_INIT_DATA_TYPE_ANATEL, 9);
IS(ESP_PHY_INIT_DATA_TYPE_ISED, 10); IS(ESP_PHY_INIT_DATA_TYPE_WPC, 11); IS(ESP_PHY_INIT_DATA_TYPE_OFCA, 12); IS(ESP_PHY_INIT_DATA_TYPE_IFETEL, 13);
IS(ESP_PHY_INIT_DATA_TYPE_RCM, 14); IS(ESP_PHY_INIT_DATA_TYPE_NUMBER, 15);
#endif
