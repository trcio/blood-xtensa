/* What cpu.blood spells out, checked by the compiler that builds IDF. */
#include "esp_cpu.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/soc.h"
#include "soc/soc_caps.h"
#include "xtensa/config/core-isa.h"

_Static_assert(SOC_CPU_CORES_NUM == 2 && RTC_CNTL_OPTIONS0_REG == 0x3ff48000 && RTC_CNTL_SW_CPU_STALL_REG == 0x3ff480ac, "registers");
_Static_assert(RTC_CNTL_SW_STALL_PROCPU_C0_M == 3 << 2 && RTC_CNTL_SW_STALL_APPCPU_C0_M == 3, "the low bits of a stall");
_Static_assert(RTC_CNTL_SW_STALL_PROCPU_C1_M == 0x3fu << 26 && RTC_CNTL_SW_STALL_APPCPU_C1_M == 0x3f << 20, "the high ones");
_Static_assert(RTC_CNTL_SW_PROCPU_RST_M == 1 << 5 && RTC_CNTL_SW_APPCPU_RST_M == 1 << 4, "resets");
_Static_assert(SOC_CPU_BREAKPOINTS_NUM == 2 && SOC_CPU_WATCHPOINTS_NUM == 2 && SOC_CPU_WATCHPOINT_MAX_REGION_SIZE == 64, "breakpoints");
_Static_assert(ESP_CPU_WATCHPOINT_LOAD == 0 && ESP_CPU_WATCHPOINT_STORE == 1 && ESP_CPU_WATCHPOINT_ACCESS == 2, "triggers");
_Static_assert(XCHAL_EXCM_LEVEL == 3 && XCHAL_HAVE_S32C1I, "the core");
_Static_assert(SOC_EXTRAM_DATA_LOW == 0x3f800000 && SOC_EXTRAM_DATA_HIGH == 0x3fc00000, "external RAM");
