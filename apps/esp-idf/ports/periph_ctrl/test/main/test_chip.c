// What IDF's own tests of esp_hw_support's small files never look at: the registers after each call, every refusal and its log
// line, eFuses this board doesn't have. Each case writes down what it sees, and traces.h holds a checksum of what gcc's build of
// IDF's C wrote: a case says what the C does, right or wrong. A case that differs prints its whole trace, to compare with what
// the same app prints when it is built without the ports and with the checksums changed.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_chip_info.h"
#include "esp_clk_tree.h"
#include "esp_cpu.h"
#include "esp_efuse.h"
#include "esp_efuse_table.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_memory_utils.h"
#include "esp_private/adc_share_hw_ctrl.h"
#include "esp_private/esp_clk.h"
#include "esp_private/esp_clk_tree_common.h"
#include "esp_private/periph_ctrl.h"
#include "esp_private/regi2c_ctrl.h"
#include "esp_private/rtc_ctrl.h"
#include "esp_private/sar_periph_ctrl.h"
#include "esp_random.h"
#include "esp_rom_efuse.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "soc/dport_reg.h"
#include "soc/efuse_reg.h"
#include "soc/regi2c_apll.h"
#include "soc/rtc.h"
#include "esp32/rtc.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/sens_reg.h"
#include "soc/soc.h"
#include "unity.h"
#include "xt_utils.h"
#include "trace.h"
#include "traces.h"

// ---- What the C calls ----

static struct {
    bool on;
    uint8_t factory[6], factory_crc, custom[6], custom_crc, version;
    esp_err_t code;
} s_fuses;

esp_err_t __real_esp_efuse_read_field_blob(const esp_efuse_desc_t *field[], void *dst, size_t bits);
esp_err_t __wrap_esp_efuse_read_field_blob(const esp_efuse_desc_t *field[], void *dst, size_t bits)
{
    if (!s_fuses.on) {
        return __real_esp_efuse_read_field_blob(field, dst, bits);
    }
    const void *from = field == ESP_EFUSE_MAC_FACTORY ? s_fuses.factory : field == ESP_EFUSE_MAC_FACTORY_CRC ? &s_fuses.factory_crc
                       : field == ESP_EFUSE_MAC_CUSTOM ? s_fuses.custom : field == ESP_EFUSE_MAC_CUSTOM_CRC ? &s_fuses.custom_crc
                       : field == ESP_EFUSE_MAC_CUSTOM_VER ? &s_fuses.version : NULL;
    note("fuse %d bits", (int)bits);
    memcpy(dst, from, bits / 8);
    return s_fuses.code;
}

static uint32_t s_revision;
uint32_t __real_efuse_hal_chip_revision(void);
IRAM_ATTR uint32_t __wrap_efuse_hal_chip_revision(void)
{
    return s_revision ? s_revision : __real_efuse_hal_chip_revision();
}

static bool s_clock_faked;
static uint32_t s_period;
uint32_t __real_rtc_clk_cal(rtc_cal_sel_t clock, uint32_t cycles);
uint32_t __wrap_rtc_clk_cal(rtc_cal_sel_t clock, uint32_t cycles)
{
    if (!s_clock_faked) {
        return __real_rtc_clk_cal(clock, cycles);
    }
    note("cal %d %lu", clock, cycles);
    return s_period;
}

static uint64_t s_ticks;
uint64_t __real_rtc_time_get(void);
IRAM_ATTR uint64_t __wrap_rtc_time_get(void)
{
    return s_ticks ? s_ticks : __real_rtc_time_get();
}

// ---- mac_addr.c ----

static void note_mac(const char *what, esp_err_t code, const uint8_t *mac)
{
    note("%s %x " MACSTR, what, code, MAC2STR(mac));
}

TEST_CASE("MAC addresses: the eFuses, every kind, every refusal", "[mac]")
{
    static const uint8_t factory[6] = {0x24, 0x6f, 0x28, 0x01, 0x02, 0xfe}, custom[6] = {0x02, 0x11, 0x22, 0x33, 0x44, 0xff};
    uint8_t mac[8], other[8];
    s_fuses.on = true;
    begin();
    for (int type = -1; type < 10; type++) {
        note("length of %d: %d", type, (int)esp_mac_addr_len_get(type));
    }
#define GET(call) memset(mac, 0xee, 8); note_mac(#call, call, mac)
    // Fuses with a wrong checksum, then right ones. A failure isn't kept.
    memcpy(s_fuses.factory, factory, 6);
    memcpy(s_fuses.custom, custom, 6);
    s_fuses.factory_crc = esp_rom_efuse_mac_address_crc8(factory, 6) ^ 0x5a;
    GET(esp_efuse_mac_get_default(mac));
    memcpy(s_fuses.factory, (uint8_t[]) {0x18, 0xfe, 0x34, 0x6a, 0x85, 0xc6}, 6);
    GET(esp_efuse_mac_get_default(mac));
    s_fuses.factory[5]++;
    GET(esp_efuse_mac_get_default(mac));
    s_fuses.factory[5] = 0xf8;
    GET(esp_efuse_mac_get_default(mac));
    s_fuses.factory[5]++;
    GET(esp_efuse_mac_get_default(mac));
    s_fuses.code = ESP_ERR_INVALID_SIZE;
    GET(esp_efuse_mac_get_default(mac));
#if !CONFIG_ESP_MAC_IGNORE_MAC_CRC_ERROR
    GET(esp_read_mac(mac, ESP_MAC_BASE));
    GET(esp_read_mac(mac, ESP_MAC_WIFI_STA));
#endif
    s_fuses.code = ESP_OK;
    for (int version = 0; version < 3; version++) {
        s_fuses.version = version;
        GET(esp_efuse_mac_get_custom(mac));
    }
    s_fuses.version = 0;
    GET(esp_read_mac(mac, ESP_MAC_EFUSE_CUSTOM));
#if CONFIG_ESP_MAC_USE_CUSTOM_MAC_AS_BASE_MAC
    GET(esp_read_mac(mac, ESP_MAC_BASE));
    GET(esp_read_mac(mac, ESP_MAC_ETH));
#endif
    memcpy(s_fuses.factory, factory, 6);
    s_fuses.factory_crc ^= 0x5a;
    s_fuses.custom_crc = esp_rom_efuse_mac_address_crc8(custom, 6);
    s_fuses.version = 1;
    GET(esp_efuse_mac_get_default(mac));
    GET(esp_efuse_mac_get_custom(mac));
    // Worked out once, then kept.
    for (int again = 0; again < 2; again++) {
        GET(esp_base_mac_addr_get(mac));
        for (int type = -1; type < 10; type++) {
            memset(mac, 0xee, 8);
            esp_err_t code = esp_read_mac(mac, type);
            note("%d: %x " MACSTR, type, code, MAC2STR(mac));
        }
    }
    for (int type = -1; type < 10; type++) {
        memcpy(other, (uint8_t[]) {0x02, 0xa0, 0xa1, 0xa2, 0xa3, 0xa4 + type}, 6);
        esp_err_t code = esp_iface_mac_addr_set(other, type), read = esp_read_mac(mac, type);
        note("set %d: %x, %x " MACSTR, type, code, read, MAC2STR(mac));
    }
    other[0] = 0x03;
    note("group %x, station %x", esp_base_mac_addr_set(other), esp_iface_mac_addr_set(other, ESP_MAC_WIFI_STA));
    other[0] = 0x04;
    note("base %x", esp_base_mac_addr_set(other));
    GET(esp_base_mac_addr_get(mac));
    note("null %x %x %x", esp_read_mac(NULL, 0), esp_iface_mac_addr_set(NULL, 0), esp_base_mac_addr_set(NULL));
    note("null %x %x", esp_derive_local_mac(NULL, mac), esp_derive_local_mac(mac, NULL));
    for (int first = 0; first < 256; first += 5) {
        other[0] = first;
        esp_err_t code = esp_derive_local_mac(mac, other);
        note("local %x " MACSTR, code, MAC2STR(mac));
    }
    finish("mac", mac_trace);
    s_fuses.on = false;
}

// ---- chip_info.c, hw_random.c ----

TEST_CASE("the chip says what its eFuses hold", "[chip]")
{
    esp_chip_info_t info;
    uint32_t fuses = REG_READ(EFUSE_BLK0_RDATA3_REG), package = (fuses >> 9 & 7) | (fuses >> 2 & 1) << 3;
    uint32_t want = CHIP_FEATURE_WIFI_BGN | (fuses & 2 ? 0 : CHIP_FEATURE_BT | CHIP_FEATURE_BLE);
    want |= package == 2 || (package >= 4 && package <= 6) ? CHIP_FEATURE_EMB_FLASH : 0;
    want |= package == 6 || package == 7 ? CHIP_FEATURE_EMB_PSRAM : 0;
    for (uint32_t revision = 0; revision < 400; revision += 99) {
        s_revision = revision;
        memset(&info, 0xff, sizeof(info));
        esp_chip_info(&info);
        s_revision = 0;
        TEST_ASSERT_EQUAL(CHIP_ESP32, info.model);
        TEST_ASSERT_EQUAL_HEX(want, info.features);
        TEST_ASSERT_EQUAL(revision ? revision : __real_efuse_hal_chip_revision(), info.revision);
        TEST_ASSERT_EQUAL(fuses & 1 ? 1 : 2, info.cores);
        TEST_ASSERT_EQUAL(0, ((uint8_t *)&info)[11]);
    }
}

TEST_CASE("random words: the wait between two, and every length", "[chip]")
{
    uint32_t wait = 16 * (esp_clk_cpu_freq() / esp_clk_apb_freq()), last = 0, same = 0;
    for (int i = 0; i < 1000; i++) {
        portDISABLE_INTERRUPTS();
        esp_random();
        uint32_t from = esp_cpu_get_cycle_count();
        uint32_t word = esp_random();
        uint32_t took = esp_cpu_get_cycle_count() - from;
        portENABLE_INTERRUPTS();
        same += word == last;
        last = word;
        // From the end of one to the end of the next, the counter was read `wait` apart, give or take the way out.
        TEST_ASSERT_GREATER_OR_EQUAL(wait - 16, took);
    }
    TEST_ASSERT_LESS_THAN(3, same);
    uint8_t bytes[48], seen[48] = {0};
    for (int length = 0; length <= 40; length++) {
        for (int start = 0; start < 4; start++) {
            for (int round = 0; round < 8; round++) {
                memset(bytes, 0x5a, sizeof(bytes));
                esp_fill_random(bytes + start, length);
                for (int i = 0; i < sizeof(bytes); i++) {
                    if (i < start || i >= start + length) {
                        TEST_ASSERT_EQUAL_HEX8(0x5a, bytes[i]);
                    } else {
                        seen[i] |= bytes[i] ^ 0x5a;
                    }
                }
            }
        }
    }
    for (int i = 0; i < 43; i++) {
        TEST_ASSERT_NOT_EQUAL(0, seen[i]);
    }
    // Memory that takes whole words only.
    uint32_t *words = heap_caps_malloc(32, MALLOC_CAP_EXEC | MALLOC_CAP_32BIT);
    if (words) {
        memset(seen, 0, sizeof(seen));
        esp_fill_random(words, 32);
        uint32_t any = 0;
        for (int i = 0; i < 8; i++) {
            any |= words[i];
        }
        TEST_ASSERT_NOT_EQUAL(0, any);
        heap_caps_free(words);
    }
    begin();
    CATCH(esp_fill_random(NULL, 4));
    finish("random", random_trace);
}

// ---- esp_clk.c ----

TEST_CASE("the time the slow clock has counted", "[clock]")
{
    static const uint64_t steps[] = {1, 0xffff, 0x100000000, 0x123456789a, 0xffffffffffff, 7};
    static const uint32_t periods[] = {0x380000, 0xf42400, 1, 0xffffff, 0xf42400, 0x7fffffff};
    begin();
    const uint32_t before = esp_clk_slowclk_cal_get();
    note("%d %d %d", esp_clk_cpu_freq(), esp_clk_apb_freq(), esp_clk_xtal_freq());
    portDISABLE_INTERRUPTS();
    uint64_t seen[2 * sizeof(steps) / sizeof(steps[0]) + 3], now = 0x1000;
    int n = 0;
    s_ticks = now;
    esp_clk_slowclk_cal_set(0);
    seen[n++] = esp_rtc_get_time_us();
    for (int i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        esp_clk_slowclk_cal_set(periods[i]);
        now += steps[i];
        s_ticks = now;
        seen[n++] = esp_clk_rtc_time();
        seen[n++] = esp_rtc_get_time_us();
    }
    uint32_t period = esp_clk_slowclk_cal_get();
    s_ticks = 0;
    esp_clk_slowclk_cal_set(0);
    esp_rtc_get_time_us();
    esp_clk_slowclk_cal_set(before);
    portENABLE_INTERRUPTS();
    for (int i = 0; i < n; i++) {
        note("%llx", seen[i]);
    }
    note("%lx", period);
    esp_clk_private_lock();
    note("locked %d", !xPortCanYield());
    esp_clk_private_unlock();
    note("locked %d", !xPortCanYield());
    finish("time", time_trace);
}

// ---- esp_clk_tree.c, esp_clk_tree_common.c ----

TEST_CASE("every clock at every precision", "[clock]")
{
    const uint32_t before = esp_clk_slowclk_cal_get(), config = REG_READ(RTC_CNTL_CLK_CONF_REG);
    begin();
    s_clock_faked = true;
    esp_clk_slowclk_cal_set(0x345678); // What start-up measured is never the same twice.
    static const uint32_t periods[] = {0x0f42400, 0, 0x0f00000, 0x1e00000};
    for (int i = 0; i < 4; i++) {
        s_period = periods[i];
        for (int source = -1; source < 15; source++) {
            for (int precision = 0; precision < 4; precision++) {
                uint32_t hertz = 0x55;
                esp_err_t code = esp_clk_tree_src_get_freq_hz(source, precision, &hertz);
                note("%d %d: %x %lu", source, precision, code, hertz);
            }
        }
        note("fifth %lu %lu %lu", esp_clk_tree_rc_fast_d256_get_freq_hz(4), esp_clk_tree_xtal32k_get_freq_hz(4), esp_clk_tree_lp_slow_get_freq_hz(4));
        // The fast clock from the oscillator, over each divider: read back only, nothing here runs from it.
        for (int divider = 0; divider < 8; divider++) {
            portDISABLE_INTERRUPTS();
            REG_WRITE(RTC_CNTL_CLK_CONF_REG, (config & ~(7 << 12)) | 1 << 29 | divider << 12);
            uint32_t hertz = esp_clk_tree_lp_fast_get_freq_hz(i & 1);
            REG_WRITE(RTC_CNTL_CLK_CONF_REG, config);
            portENABLE_INTERRUPTS();
            note("over %d: %lu", divider + 1, hertz);
        }
    }
    s_clock_faked = false;
    note("null %x", esp_clk_tree_src_get_freq_hz(SOC_MOD_CLK_APB, 0, NULL));
    note("enable %x %x", esp_clk_tree_enable_src(SOC_MOD_CLK_APB, true), esp_clk_tree_enable_src(99, false));
    esp_clk_slowclk_cal_set(before);
    finish("clocks", clocks_trace);
}

// ---- periph_ctrl.c ----

// What the console, the flash and the system's timers run on stays on.
static bool needed(int module)
{
    return module == PERIPH_UART0_MODULE || module == PERIPH_SPI_MODULE || module == PERIPH_TIMG0_MODULE || module == PERIPH_TIMG1_MODULE;
}

static void note_registers(const char *what, int module)
{
    note("%s %d: %08lx %08lx %08lx %08lx %02lx %02lx", what, module, DPORT_REG_READ(DPORT_PERIP_CLK_EN_REG), DPORT_REG_READ(DPORT_PERIP_RST_EN_REG),
         DPORT_REG_READ(DPORT_WIFI_CLK_EN_REG), DPORT_REG_READ(DPORT_CORE_RST_EN_REG), DPORT_REG_READ(DPORT_PERI_CLK_EN_REG),
         DPORT_REG_READ(DPORT_PERI_RST_EN_REG));
}

TEST_CASE("each module's clock and reset", "[periph]")
{
    begin();
    for (int module = 0; module < PERIPH_MODULE_MAX; module++) {
        if (needed(module)) {
            periph_module_enable(module);
            note_registers("on", module);
            continue;
        }
        while (1) { // Nobody has it at the end, whoever had it before.
            periph_module_enable(module);
            uint8_t users = periph_rcc_release_enter(module);
            periph_rcc_release_exit(module, users + 1);
            if (users == 0) {
                break;
            }
            for (int i = 0; i <= users; i++) {
                periph_module_disable(module);
            }
        }
        note_registers("on", module);
        periph_module_enable(module);
        periph_module_disable(module);
        note_registers("held", module);
        periph_module_reset(module);
        note_registers("reset", module);
        periph_module_disable(module);
        note_registers("off", module);
        periph_module_reset(module);
        note_registers("reset", module);
        periph_module_disable(module); // One too many: 255 of them.
        note_registers("below", module);
        periph_module_enable(module);
        note_registers("back", module);
        periph_module_enable(module);
        note_registers("on", module);
        periph_module_disable(module);
    }
    for (int i = 0; i < 3; i++) {
        uint8_t users = periph_rcc_acquire_enter(PERIPH_SARADC_MODULE);
        note("inside %d", !xPortCanYield());
        periph_rcc_acquire_exit(PERIPH_SARADC_MODULE, users);
        note("before %d, inside %d", users, !xPortCanYield());
    }
    for (int i = 0; i < 4; i++) {
        uint8_t users = periph_rcc_release_enter(PERIPH_SARADC_MODULE);
        periph_rcc_release_exit(PERIPH_SARADC_MODULE, users);
        note("after %d", users);
    }
    periph_rcc_enter();
    note("inside %d", !xPortCanYield());
    periph_rcc_exit();
    for (int i = 0; i < 2; i++) {
        wifi_bt_common_module_enable();
        note_registers("radio on", i);
    }
    for (int i = 0; i < 2; i++) {
        wifi_bt_common_module_disable();
        note_registers("radio off", i);
    }
#if CONFIG_ESP_WIFI_ENABLED
    wifi_module_enable();
    note_registers("wifi on", 0);
    wifi_module_disable();
    note_registers("wifi off", 0);
#endif
    // The cryptography shares resets: each module takes others' bits out of reset with its own, and puts only its own back.
    for (int module = PERIPH_AES_MODULE; module <= PERIPH_RSA_MODULE; module++) {
        periph_module_disable(module); // It was left on by one.
        DPORT_REG_WRITE(DPORT_PERI_RST_EN_REG, 0x1f);
        periph_module_enable(module);
        note_registers("out of reset", module);
        periph_module_disable(module);
        note_registers("in reset", module);
        DPORT_REG_WRITE(DPORT_PERI_RST_EN_REG, 0);
    }
    CATCH(periph_module_enable(PERIPH_MODULE_MAX));
    CATCH(periph_module_disable(PERIPH_MODULE_MAX));
    CATCH(periph_module_reset(-1));
    finish("modules", modules_trace);
}

// ---- sar_periph_ctrl.c, adc_share_hw_ctrl.c, regi2c_ctrl.c ----

TEST_CASE("the SAR's power", "[adc]")
{
    begin();
#define POWER(call) call; note(#call " %05lx", REG_READ(SENS_SAR_MEAS_WAIT2_REG) & 0xc0000)
    POWER(sar_periph_ctrl_init());
    POWER(sar_periph_ctrl_power_disable());
    POWER(sar_periph_ctrl_power_enable());
    POWER(sar_periph_ctrl_adc_oneshot_power_acquire());
    POWER(sar_periph_ctrl_power_disable());
    POWER(sar_periph_ctrl_adc_continuous_power_acquire());
    POWER(sar_periph_ctrl_pwdet_power_acquire());
    POWER(sar_periph_ctrl_adc_oneshot_power_release());
    POWER(sar_periph_ctrl_adc_continuous_power_release());
    POWER(sar_periph_ctrl_pwdet_power_release());
    CATCH(sar_periph_ctrl_pwdet_power_release());
    note("inside %d", !xPortCanYield());
    POWER(sar_periph_ctrl_pwdet_power_acquire());
    POWER(sar_periph_ctrl_pwdet_power_acquire());
    POWER(sar_periph_ctrl_pwdet_power_release());
    finish("sar", sar_trace);
}

static void try_locks(void *arg)
{
    for (int unit = 0; unit < 3; unit++) {
        esp_err_t code = adc_lock_try_acquire(unit);
        note("another's try %d: %x", unit, code);
        if (code == ESP_OK) {
            adc_lock_release(unit);
        }
    }
    xSemaphoreGive(arg);
    vTaskDelete(NULL);
}

TEST_CASE("the ADC's locks and users", "[adc]")
{
    SemaphoreHandle_t done = xSemaphoreCreateBinary();
    begin();
    for (int unit = 0; unit < 3; unit++) {
        note("release %d: %x", unit, adc_lock_release(unit));
    }
    for (int unit = -1; unit < 3; unit++) {
        note("acquire %d: %x", unit, adc_lock_acquire(unit));
        xTaskCreate(try_locks, "try", 4096, done, 6, NULL);
        xSemaphoreTake(done, portMAX_DELAY);
        note("release %d: %x", unit, adc_lock_release(unit));
    }
    note("wifi %x %x", adc2_wifi_acquire(), adc2_wifi_release());
    adc_apb_periph_claim();
    adc_apb_periph_claim();
    adc_apb_periph_free();
    adc_apb_periph_free();
    CATCH(adc_apb_periph_free());
    note("inside %d", !xPortCanYield());
    adc_apb_periph_claim();
    finish("locks", locks_trace);
    vSemaphoreDelete(done);
}

TEST_CASE("the analog blocks' registers", "[adc]")
{
    begin();
    regi2c_saradc_enable();
    regi2c_saradc_enable();
    regi2c_saradc_disable();
    regi2c_saradc_disable();
    note("inside %d", !xPortCanYield());
    regi2c_enter_critical();
    note("inside %d", !xPortCanYield());
    regi2c_exit_critical();
    // The audio PLL's, which nothing here uses.
    CLEAR_PERI_REG_MASK(ANA_CONFIG_REG, I2C_APLL_M);
    uint8_t before = regi2c_ctrl_read_reg(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2);
    for (int i = 0; i < 4; i++) {
        regi2c_ctrl_write_reg(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2, 0x11 * i);
        note("%x", regi2c_ctrl_read_reg(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2));
        regi2c_ctrl_write_reg_mask(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2, 4, 2, 5 - i);
        note("%x %x", regi2c_ctrl_read_reg(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2), regi2c_ctrl_read_reg_mask(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2, 5, 1));
    }
    regi2c_ctrl_write_reg(I2C_APLL, I2C_APLL_HOSTID, I2C_APLL_DSDM2, before);
    finish("analog", analog_trace);
}

// ---- cpu.c, esp_cpu_intr.c, esp_memory_utils.c ----

static void note_breaks(void)
{
    uint32_t on, a0, a1, d0, d1, c0, c1;
    RSR(IBREAKENABLE, on);
    RSR(IBREAKA_0, a0);
    RSR(IBREAKA_1, a1);
    RSR(DBREAKA_0, d0);
    RSR(DBREAKA_1, d1);
    RSR(DBREAKC_0, c0);
    RSR(DBREAKC_1, c1);
    note("%lx %08lx %08lx, %08lx %08lx, %08lx %08lx", on, a0, a1, d0, c0, d1, c1);
}

TEST_CASE("breakpoints and watchpoints, by their registers", "[cpu]")
{
    begin();
    // Addresses nothing runs at or uses.
    for (int n = 0; n < 2; n++) {
        note("%x", esp_cpu_set_breakpoint(n, (void *)(0x40001000 + n)));
        note_breaks();
    }
    for (int n = 0; n < 2; n++) {
        note("%x", esp_cpu_clear_breakpoint(n));
        note_breaks();
    }
    for (int n = -1; n < 3; n++) {
        for (int trigger = 0; trigger < 4; trigger++) {
            for (int size = 1; size <= 128; size += size < 8 ? 1 : size) {
                note("%d %d %d: %x", n, trigger, size, esp_cpu_set_watchpoint(n, (void *)0x3ff00f80, size, trigger));
                note_breaks();
            }
            note("%x", esp_cpu_set_watchpoint(n, (void *)0x3ff00f84, 8, trigger));
            note("%x", esp_cpu_set_watchpoint(n, (void *)0x3ff00f82, 2, trigger));
        }
    }
    for (int n = 0; n < 2; n++) {
        note("%x", esp_cpu_clear_watchpoint(n));
        note_breaks();
    }
    finish("breaks", breaks_trace);
}

TEST_CASE("compare and set", "[cpu]")
{
    static volatile uint32_t word;
    word = 5;
    TEST_ASSERT_FALSE(esp_cpu_compare_and_set(&word, 4, 9));
    TEST_ASSERT_EQUAL(5, word);
    TEST_ASSERT_TRUE(esp_cpu_compare_and_set(&word, 5, 9));
    TEST_ASSERT_EQUAL(9, word);
    TEST_ASSERT_TRUE(esp_cpu_compare_and_set(&word, 9, 9));
    begin();
    CATCH(esp_cpu_stall(2));
    CATCH(esp_cpu_unstall(-1));
    CATCH(esp_cpu_reset(2));
    finish("cores", cores_trace);
}

#if !CONFIG_FREERTOS_UNICORE
static volatile uint32_t s_turns;
static volatile bool s_stop;
static void IRAM_ATTR turn(void *arg)
{
    portDISABLE_INTERRUPTS();
    while (!s_stop) {
        s_turns++;
    }
    portENABLE_INTERRUPTS();
    xSemaphoreGive(arg);
    vTaskDelete(NULL);
}

TEST_CASE("a stalled core stands still", "[cpu][board]")
{
    SemaphoreHandle_t done = xSemaphoreCreateBinary();
    s_stop = false;
    xTaskCreatePinnedToCore(turn, "turn", 2048, done, 6, NULL, 1);
    vTaskDelay(2);
    // QEMU doesn't stop the core, so what was seen waits until the task has ended.
    int moving = 0, still = 0, held = 0, let_go = 0;
    for (int i = 0; i < 20; i++) {
        uint32_t before = s_turns;
        esp_rom_delay_us(20);
        moving += s_turns != before;
        esp_cpu_stall(1);
        esp_rom_delay_us(1);
        before = s_turns;
        esp_rom_delay_us(20);
        still += s_turns == before;
        held += (REG_READ(RTC_CNTL_OPTIONS0_REG) & 0xf) == 2 && (REG_READ(RTC_CNTL_SW_CPU_STALL_REG) & 0xfff00000) == 0x02100000;
        esp_cpu_unstall(1);
        let_go += (REG_READ(RTC_CNTL_OPTIONS0_REG) & 0xf) == 0 && (REG_READ(RTC_CNTL_SW_CPU_STALL_REG) & 0xfff00000) == 0;
    }
    s_stop = true;
    TEST_ASSERT_TRUE(xSemaphoreTake(done, 1000));
    TEST_ASSERT_EQUAL(20, moving);
    TEST_ASSERT_EQUAL(20, held);
    TEST_ASSERT_EQUAL(20, let_go);
    TEST_ASSERT_EQUAL(20, still);
    vSemaphoreDelete(done);
}
#endif

TEST_CASE("what each interrupt is", "[cpu]")
{
    begin();
    for (int core = 0; core < 2; core++) {
        for (int n = 0; n < 32; n++) {
            esp_cpu_intr_desc_t desc;
            esp_cpu_intr_get_desc(core, n, &desc);
            note("%d %d: %d %d %lx", core, n, desc.priority, desc.type, desc.flags);
        }
    }
    esp_cpu_intr_desc_t desc;
    CATCH(esp_cpu_intr_get_desc(2, 0, &desc));
    CATCH(esp_cpu_intr_get_desc(0, 0, NULL));
    finish("interrupts", interrupts_trace);
}

TEST_CASE("what each address is", "[cpu]")
{
    static const uint32_t edges[] = {
        4, 0x3f400000, 0x3f800000, 0x3fc00000, 0x3ff80000, 0x3ff82000, 0x3ff90000, 0x3ffae000, 0x40000000, 0x40070000, 0x40078000, 0x40080000,
        0x400a0000, 0x400aa000, 0x400c0000, 0x400c2000, 0x400d0000, 0x40400000, 0x50000000, 0x50002000, 0x80000000, 0xfffffffc
    };
    begin();
    for (int i = 0; i < sizeof(edges) / sizeof(edges[0]); i++) {
        for (int off = -4; off < 4; off += 3) {
            const void *p = (void *)(edges[i] + off);
            note("%08lx %d%d%d%d", (uint32_t)p, esp_ptr_executable(p), esp_ptr_byte_accessible(p), esp_ptr_external_ram(p), esp_ptr_dma_ext_capable(p));
        }
    }
    finish("addresses", addresses_trace);
}

// ---- rtc_module.c ----

static volatile uint32_t s_calls[3];
static void IRAM_ATTR count(void *arg)
{
    s_calls[(int)arg]++;
    CLEAR_PERI_REG_MASK(RTC_CNTL_SLP_TIMER1_REG, RTC_CNTL_MAIN_TIMER_ALARM_EN_M);
}

// The RTC's own timer, `ticks` of the slow clock from now.
static void alarm(uint32_t ticks)
{
    uint64_t at = __real_rtc_time_get() + ticks;
    REG_WRITE(RTC_CNTL_INT_CLR_REG, RTC_CNTL_MAIN_TIMER_INT_CLR);
    REG_WRITE(RTC_CNTL_SLP_TIMER0_REG, (uint32_t)at);
    REG_WRITE(RTC_CNTL_SLP_TIMER1_REG, (uint32_t)(at >> 32) | RTC_CNTL_MAIN_TIMER_ALARM_EN_M);
    SET_PERI_REG_MASK(RTC_CNTL_INT_ENA_REG, RTC_CNTL_MAIN_TIMER_INT_ENA);
}

static void note_calls(const char *what)
{
    note("%s: %lu %lu %lu", what, s_calls[0], s_calls[1], s_calls[2]);
    memset((void *)s_calls, 0, sizeof(s_calls));
}

TEST_CASE("the RTC's interrupt goes to every handler that takes it", "[rtc][board]")
{
    const uint32_t bit = RTC_CNTL_MAIN_TIMER_INT_ENA;
    begin();
    note("none %x", rtc_isr_deregister(count, (void *)0));
    note("%x %x %x", rtc_isr_register(count, (void *)0, bit, 0), rtc_isr_register(count, (void *)1, bit, RTC_INTR_FLAG_IRAM),
         rtc_isr_register(count, (void *)2, RTC_CNTL_SDIO_IDLE_INT_ENA, RTC_INTR_FLAG_IRAM));
    alarm(150);
    vTaskDelay(20);
    note_calls("both");
    // Without the cache only those marked for it may come: the last to be registered decides for each bit.
    int core = -1;
    uint32_t before = REG_READ(RTC_CNTL_INT_ENA_REG);
    for (int i = 0; i < 2; i++) {
        rtc_isr_noniram_disable(i);
        core = REG_READ(RTC_CNTL_INT_ENA_REG) != before ? i : core;
        note("%d: %lx", i, REG_READ(RTC_CNTL_INT_ENA_REG) & bit);
        rtc_isr_noniram_enable(i);
        note("%d: %lx", i, REG_READ(RTC_CNTL_INT_ENA_REG) & bit);
    }
    note("%x", rtc_isr_deregister(count, (void *)1)); // The middle one, and then its bit is held back.
    rtc_isr_noniram_disable(xPortGetCoreID());
    rtc_isr_noniram_disable(!xPortGetCoreID());
    note("held %lx", REG_READ(RTC_CNTL_INT_ENA_REG) & bit);
    alarm(150);
    CLEAR_PERI_REG_MASK(RTC_CNTL_INT_ENA_REG, bit);
    vTaskDelay(20);
    note_calls("held");
    rtc_isr_noniram_enable(xPortGetCoreID());
    rtc_isr_noniram_enable(!xPortGetCoreID());
    vTaskDelay(20);
    note_calls("let go");
    note("%x %x", rtc_isr_deregister(count, (void *)1), rtc_isr_deregister(count, (void *)2));
    alarm(150);
    vTaskDelay(20);
    note_calls("one");
    note("%x %x", rtc_isr_deregister(count, (void *)0), rtc_isr_deregister(count, (void *)0));
    CLEAR_PERI_REG_MASK(RTC_CNTL_INT_ENA_REG, bit);
    CLEAR_PERI_REG_MASK(RTC_CNTL_SLP_TIMER1_REG, RTC_CNTL_MAIN_TIMER_ALARM_EN_M);
    finish("rtc", rtc_trace);
}

void app_main(void)
{
    unity_run_menu();
}
