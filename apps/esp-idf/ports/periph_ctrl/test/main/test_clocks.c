// The same for the files that set the clocks up: what start-up leaves in the registers, and the arithmetic of rtc_clk.c and
// rtc_time.c. This file is first in the app, so its cases run before another has changed anything.
#include "esp_private/esp_clk.h"
#include "esp_private/rtc_clk.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "soc/dport_reg.h"
#include "soc/i2s_reg.h"
#include "soc/rtc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_io_reg.h"
#include "soc/syscon_reg.h"
#include "unity.h"
#include "trace.h"
#include "traces.h"

static const uint32_t s_registers[] = {
    RTC_CNTL_OPTIONS0_REG, RTC_CNTL_TIMER1_REG, RTC_CNTL_ANA_CONF_REG, RTC_CNTL_CLK_CONF_REG, RTC_CNTL_BIAS_CONF_REG, RTC_CNTL_REG,
    RTC_CNTL_PWC_REG, RTC_CNTL_DIG_PWC_REG, RTC_CNTL_DIG_ISO_REG, DPORT_PRO_CACHE_CTRL1_REG, DPORT_APP_CACHE_CTRL1_REG, DPORT_ROM_FO_CTRL_REG,
    DPORT_SRAM_FO_CTRL_0_REG, DPORT_SRAM_FO_CTRL_1_REG, DPORT_TAG_FO_CTRL_REG, DPORT_PERIP_CLK_EN_REG, DPORT_PERIP_RST_EN_REG,
    DPORT_PERI_CLK_EN_REG, DPORT_PERI_RST_EN_REG, DPORT_WIFI_CLK_EN_REG, DPORT_CORE_RST_EN_REG, DPORT_CPU_PER_CONF_REG,
    SYSCON_SYSCLK_CONF_REG, SYSCON_XTAL_TICK_CONF_REG, SYSCON_PLL_TICK_CONF_REG, RTC_IO_XTAL_32K_PAD_REG
};
#define REGISTERS (sizeof(s_registers) / sizeof(s_registers[0]))

static uint32_t read_register(uint32_t at)
{
    return IS_DPORT_REG(at) ? DPORT_REG_READ(at) : REG_READ(at);
}

static void write_register(uint32_t at, uint32_t value)
{
    if (IS_DPORT_REG(at)) {
        DPORT_REG_WRITE(at, value);
    } else {
        REG_WRITE(at, value);
    }
}

TEST_CASE("what start-up leaves in the clocks' registers", "[clock]")
{
    begin();
    for (int i = 0; i < REGISTERS; i++) {
        note("%08lx: %08lx", s_registers[i], read_register(s_registers[i]));
    }
    note("crystal %d, bus %lu, slow from %d, fast from %d", rtc_clk_xtal_freq_get(), rtc_clk_apb_freq_get(), rtc_clk_slow_src_get(),
         rtc_clk_fast_src_get());
    finish("startup", startup_trace);
}

TEST_CASE("rtc_init with everything forced on before it", "[clock]")
{
    // The bits rtc_init clears, all of which keep something powered, clocked or connected: at start-up most are clear already.
    static const struct {
        uint32_t at, bits;
    } forced[] = {
        {RTC_CNTL_CLK_CONF_REG, RTC_CNTL_CK8M_FORCE_PU},
        {RTC_CNTL_OPTIONS0_REG, RTC_CNTL_XTL_FORCE_PU | RTC_CNTL_BIAS_CORE_FORCE_PU | RTC_CNTL_BIAS_I2C_FORCE_PU | RTC_CNTL_BIAS_FORCE_NOSLEEP |
                                RTC_CNTL_BBPLL_FORCE_PU | RTC_CNTL_BBPLL_I2C_FORCE_PU},
        {RTC_CNTL_REG, RTC_CNTL_FORCE_PU | RTC_CNTL_DBOOST_FORCE_PU},
        {RTC_CNTL_DIG_PWC_REG, RTC_CNTL_LSLP_MEM_FORCE_PU | RTC_CNTL_DG_WRAP_FORCE_PU | RTC_CNTL_WIFI_FORCE_PU | RTC_CNTL_ROM0_FORCE_PU |
                               RTC_CNTL_INTER_RAM0_FORCE_PU | RTC_CNTL_INTER_RAM1_FORCE_PU | RTC_CNTL_INTER_RAM2_FORCE_PU |
                               RTC_CNTL_INTER_RAM3_FORCE_PU | RTC_CNTL_INTER_RAM4_FORCE_PU},
        {RTC_CNTL_PWC_REG, RTC_CNTL_FASTMEM_FORCE_PU | RTC_CNTL_SLOWMEM_FORCE_PU | RTC_CNTL_PWC_FORCE_PU | RTC_CNTL_FASTMEM_FORCE_NOISO |
                           RTC_CNTL_SLOWMEM_FORCE_NOISO | RTC_CNTL_FORCE_NOISO},
        {RTC_CNTL_DIG_ISO_REG, RTC_CNTL_DG_WRAP_FORCE_NOISO | RTC_CNTL_WIFI_FORCE_NOISO | RTC_CNTL_INTER_RAM0_FORCE_NOISO |
                               RTC_CNTL_INTER_RAM1_FORCE_NOISO | RTC_CNTL_INTER_RAM2_FORCE_NOISO | RTC_CNTL_INTER_RAM3_FORCE_NOISO |
                               RTC_CNTL_INTER_RAM4_FORCE_NOISO | RTC_CNTL_ROM0_FORCE_NOISO | RTC_CNTL_DG_PAD_FORCE_UNHOLD |
                               RTC_CNTL_DG_PAD_FORCE_NOISO},
        {DPORT_PRO_CACHE_CTRL1_REG, DPORT_PRO_CMMU_FORCE_ON},
        {DPORT_APP_CACHE_CTRL1_REG, DPORT_APP_CMMU_FORCE_ON},
        {DPORT_ROM_FO_CTRL_REG, 0xff},
        {DPORT_SRAM_FO_CTRL_0_REG, 0xffffffff},
        {DPORT_SRAM_FO_CTRL_1_REG, 1},
        {DPORT_TAG_FO_CTRL_REG, 0x101},
    };
    static uint32_t before[REGISTERS], after[8][REGISTERS];
    const uint32_t enabled = REG_READ(RTC_CNTL_INT_ENA_REG);
    begin();
    portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
    portENTER_CRITICAL(&lock);
    for (int i = 0; i < REGISTERS; i++) {
        before[i] = read_register(s_registers[i]);
    }
    for (int way = 0; way < 8; way++) {
        for (int i = 0; i < sizeof(forced) / sizeof(forced[0]); i++) {
            write_register(forced[i].at, read_register(forced[i].at) | forced[i].bits);
        }
        rtc_config_t config = {.ck8m_wait = 20 + way, .xtal_wait = 129 + way, .pll_wait = 65 + way, .clkctl_init = way & 1, .pwrctl_init = way >> 1 & 1,
                               .rtc_dboost_fpd = way >> 2};
        rtc_init(config);
        for (int i = 0; i < REGISTERS; i++) {
            after[way][i] = read_register(s_registers[i]);
        }
        for (int i = 0; i < REGISTERS; i++) {
            write_register(s_registers[i], before[i]);
        }
    }
    uint32_t left = REG_READ(RTC_CNTL_INT_ENA_REG);
    REG_WRITE(RTC_CNTL_INT_ENA_REG, enabled);
    portEXIT_CRITICAL(&lock);
    for (int way = 0; way < 8; way++) {
        for (int i = 0; i < REGISTERS; i++) {
            note("%d %08lx: %08lx", way, s_registers[i], after[way][i]);
        }
    }
    note("interrupts %lx", left);
    finish("forced", forced_trace);
}

TEST_CASE("the regulator of the flash's supply", "[clock]")
{
    const uint32_t before = REG_READ(RTC_CNTL_SDIO_CONF_REG);
    begin();
    rtc_vddsdio_config_t now = rtc_vddsdio_get_config();
    note("%d %d %d", now.force, now.enable, now.tieh);
    // The register is read and written back at once: the flash's supply never changes for longer.
    for (int i = 0; i < 64; i++) {
        rtc_vddsdio_config_t config = {.force = 1, .enable = now.enable, .tieh = now.tieh, .drefh = i & 3, .drefm = i >> 2 & 3, .drefl = i >> 4};
        portDISABLE_INTERRUPTS();
        rtc_vddsdio_set_config(config);
        uint32_t written = REG_READ(RTC_CNTL_SDIO_CONF_REG);
        rtc_vddsdio_config_t back = rtc_vddsdio_get_config();
        REG_WRITE(RTC_CNTL_SDIO_CONF_REG, before);
        portENABLE_INTERRUPTS();
        note("%08lx: %d %d %d %d %d %d", written, back.force, back.enable, back.tieh, back.drefh, back.drefm, back.drefl);
    }
    finish("supply", supply_trace);
}

TEST_CASE("the audio PLL's settings and the CPU's", "[clock]")
{
    begin();
    for (uint32_t hertz = 0; hertz < 140000000; hertz = hertz < 5000000 ? hertz + 1234567 : hertz + hertz / 23 + 12345) {
        uint32_t o_div = 9999, sdm0 = 9999, sdm1 = 9999, sdm2 = 9999;
        uint32_t real = hertz ? rtc_clk_apll_coeff_calc(hertz, &o_div, &sdm0, &sdm1, &sdm2) : 0;
        note("%lu: %lu, %lu %lu %lu %lu", hertz, real, o_div, sdm0, sdm1, sdm2);
    }
    static const uint32_t exact[] = {5303031, 5303030, 11289600 * 4, 12288000 * 4, 24576000 * 4, 125000000, 125000001, 40000000, 80000000};
    for (int i = 0; i < sizeof(exact) / sizeof(exact[0]); i++) {
        uint32_t o_div = 9999, sdm0 = 9999, sdm1 = 9999, sdm2 = 9999;
        uint32_t real = rtc_clk_apll_coeff_calc(exact[i], &o_div, &sdm0, &sdm1, &sdm2);
        note("%lu: %lu, %lu %lu %lu %lu", exact[i], real, o_div, sdm0, sdm1, sdm2);
    }
    for (uint32_t mhz = 0; mhz <= 320; mhz++) {
        rtc_cpu_freq_config_t config = {.freq_mhz = 9999};
        if (rtc_clk_cpu_freq_mhz_to_config(mhz, &config)) {
            note("%lu: %d %lu %lu %lu", mhz, config.source, config.source_freq_mhz, config.div, config.freq_mhz);
        }
    }
    rtc_cpu_freq_config_t now;
    rtc_clk_cpu_freq_get_config(&now);
    note("now %d %lu %lu %lu", now.source, now.source_freq_mhz, now.div, now.freq_mhz);
    // The frequencies kept for others: put back at once.
    static const uint32_t kept[] = {0, 1, 26, 40, 0x12345, 80000000, 81234567, 0xffffffff};
    const uint32_t crystal = rtc_clk_xtal_freq_get(), bus = rtc_clk_apb_freq_get();
    for (int i = 0; i < sizeof(kept) / sizeof(kept[0]); i++) {
        portDISABLE_INTERRUPTS();
        rtc_clk_xtal_freq_update(kept[i]);
        uint32_t crystal_back = rtc_clk_xtal_freq_get();
        rtc_clk_xtal_freq_update(crystal);
        rtc_clk_apb_freq_update(kept[i]);
        uint32_t bus_back = rtc_clk_apb_freq_get();
        rtc_clk_apb_freq_update(bus);
        portENABLE_INTERRUPTS();
        note("%lx: %lx %lu", kept[i], crystal_back, bus_back);
    }
    finish("settings", settings_trace);
}

TEST_CASE("ticks of the slow clock and microseconds", "[clock]")
{
    static const uint32_t periods[] = {1, 0x2000, 0x350000, 0xf42400, 0xffffffff};
    begin();
    for (int i = 0; i < sizeof(periods) / sizeof(periods[0]); i++) {
        for (int shift = 0; shift < 64; shift += 3) {
            uint64_t n = 0x9234567890abcdefULL >> shift;
            note("%lx %llx: %llx %llx", periods[i], n, rtc_time_us_to_slowclk(n, periods[i]), rtc_time_slowclk_to_us(n, periods[i]));
        }
        note("%lx: %lu %lu", periods[i], rtc_clk_freq_cal(periods[i]), rtc_clk_freq_to_period(periods[i]));
    }
    note("none %lu", rtc_clk_freq_cal(0));
    CATCH(rtc_time_us_to_slowclk(5, 0));
    CATCH(rtc_clk_cal_ratio(RTC_CAL_RTC_MUX, 0));
    CATCH(rtc_clk_cal(RTC_CAL_RTC_MUX, 32767));
    finish("ticks", ticks_trace);
    uint64_t from = rtc_time_get();
    esp_rom_delay_us(10000);
    uint32_t took = rtc_time_get() - from;
    TEST_ASSERT_UINT32_WITHIN(300, 1500, took); // Of 150 kHz, more or less.
}

TEST_CASE("the 32 kHz pads and the oscillators, by their registers", "[clock]")
{
    begin();
#define PADS(call) call; note(#call ": %08lx %08lx %08lx %08lx %08lx, %d %d %d", REG_READ(RTC_IO_XTAL_32K_PAD_REG), REG_READ(RTC_CNTL_CLK_CONF_REG), \
                              REG_READ(RTC_CNTL_TIMER1_REG), REG_READ(RTC_CNTL_ANA_CONF_REG), REG_READ(RTC_CNTL_OPTIONS0_REG), rtc_clk_32k_enabled(), rtc_clk_8m_enabled(), \
                              rtc_clk_8md256_enabled())
    PADS(rtc_clk_32k_enable(true));
    PADS(rtc_clk_32k_enable(false));
    PADS(rtc_clk_32k_enable_external());
    PADS(rtc_clk_32k_disable_external());
    PADS(rtc_clk_32k_bootstrap(0));
    PADS(rtc_clk_32k_bootstrap(3));
    PADS(rtc_clk_32k_enable(false));
    PADS(rtc_clk_8m_enable(true, true));
    PADS(rtc_clk_8m_enable(true, false));
    PADS(rtc_clk_8m_enable(false, true));
    PADS(rtc_clk_8m_enable(true, false));
    PADS(rtc_dig_clk8m_enable());
    note("%d", rtc_dig_8m_enabled());
    PADS(rtc_dig_clk8m_disable());
    note("%d", rtc_dig_8m_enabled());
    PADS(rtc_clk_apll_enable(true));
    PADS(rtc_clk_apll_enable(false));
    CATCH(rtc_clk_fast_src_set(7));
    CATCH(rtc_clk_slow_src_set(7));
    finish("oscillators", oscillators_trace);
}
