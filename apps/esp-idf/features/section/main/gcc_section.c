/* gcc's own placement of what ../blood/section.blood places: the reference each case compares with. */
#include "esp_attr.h"
#include "esp_private/startup_internal.h"

RTC_DATA_ATTR uint32_t gcc_rtc_data[3] = { 0x12345678, 0, 1 };
RTC_DATA_ATTR uint32_t gcc_rtc_zero[4] = { 0 };
__attribute__((section(".rtc.bss"))) uint32_t gcc_rtc_bss[4];
RTC_NOINIT_ATTR uint32_t gcc_rtc_noinit[2];
__NOINIT_ATTR uint32_t gcc_noinit[2];
uint32_t gcc_runs[2], gcc_saw_blood_run;
extern uint32_t blood_runs[2];

ESP_SYSTEM_INIT_FN(gcc_init, SECONDARY, BIT(0), 251)
{
    gcc_runs[0]++;
    gcc_saw_blood_run = blood_runs[0];
    return ESP_OK;
}

__attribute__((constructor)) void gcc_constructor(void)
{
    gcc_runs[1]++;
}

RTC_IRAM_ATTR uint32_t gcc_wake_stub(uint32_t x)
{
    gcc_rtc_data[1]++;
    return x * 0x12345679u ^ 0x0BADCAFEu;
}

IRAM_ATTR uint32_t gcc_iram_pick(uint32_t x)
{
    switch (x) {
    case 0: return 0x11112222;
    case 1: return 77;
    case 2: return 0x33334444;
    case 3: return 5;
    case 4: return 0x55556666;
    case 5: return 123456;
    case 6: return 0x77778888;
    case 7: return 9;
    default: return x;
    }
}
