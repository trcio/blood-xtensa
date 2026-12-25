/* Every function of esp_wifi's and esp_phy's ports, with the radio libraries played by calls.c. */
#include <stdlib.h>
#include "calls.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern wifi_mac_time_update_cb_t s_wifi_mac_time_update_cb;
uint32_t phy_enter_critical(void); void phy_exit_critical(uint32_t level); bool phy_enabled_modem_contains(esp_phy_modem_t modem);
int pp_printf(const char *format, ...); int sc_printf(const char *format, ...); int core_printf(const char *format, ...); int net80211_printf(const char *format, ...);
int target_printf(const char *format, ...); int wapi_printf(const char *format, ...); int mesh_printf(const char *format, ...); int phy_printf(const char *format, ...); int rtc_printf(const char *format, ...);
void set_xpd_sar(bool on); void phy_i2c_enter_critical(void); void phy_i2c_exit_critical(void); void phy_set_pwdet_power(bool on); void phy_set_tsens_power(bool on); int16_t phy_get_tsens_value(void);
esp_err_t phy_query_used_time(uint64_t *used, esp_phy_modem_t modem); esp_err_t phy_clear_used_time(esp_phy_modem_t modem); esp_err_t esp_phy_update_init_data(int type);
void wifi_apb80m_request(void); void wifi_apb80m_release(void); esp_err_t ieee80211_ftm_attach(void); esp_err_t nan_start(void); int ieee80211_set_tim(void *p, int n); bool hostap_query_mac_in_list(const uint8_t *p, int n);

static void answer_with(const char *name, int at, int with) { answers_for = name; answers_at = at; answers_with = with; }

static void printing(void)
{
    static int (*const all[])(const char *, ...) = { pp_printf, sc_printf, core_printf, net80211_printf, target_printf, wapi_printf, mesh_printf, phy_printf, rtc_printf };
    for (int i = 0; i < 9; i++) {
        say("printed: %d", all[i]("one %d, two %s, three %c, four %lld\n", 1, "2", '3', 4LL));
        say("printed: %d %d %d %d", all[i]("a"), all[i](""), all[i]("ab"), all[i]("\n \r\n"));
        say("printed: %d", all[i]("spaces  \r\n \n"));
    }
    say("printed: %d", pp_printf("%s", "0123456789012345678901234567890123456789012345678901234567890123456789012345"));
    say("printed: %d", pp_printf("%s", "01234567890123456789012345678901234567890123456789012345678901234567890123456 "));
}

static void lines(void)
{
    set_xpd_sar(false); set_xpd_sar(true); set_xpd_sar(true); set_xpd_sar(false); set_xpd_sar(false);
    phy_i2c_enter_critical(); phy_i2c_exit_critical();
    phy_set_pwdet_power(true); phy_set_tsens_power(true);
    say("temperature %d", phy_get_tsens_value());
    uint32_t level = phy_enter_critical(); phy_exit_critical(level);
    say("level %d", (int)level);
    say("stubs: %x %x %x", ieee80211_ftm_attach(), nan_start(), (int)esp_wifi_deinit());
#ifndef CONFIG_ESP_WIFI_SOFTAP_SUPPORT
    say("stubs: %d %d", ieee80211_set_tim(NULL, 1), hostap_query_mac_in_list(NULL, 1));
#endif
}
static void antennas(void)
{
    esp_phy_ant_config_t got, sets[] = { { 0, 0, 0, 1, 2 }, { 1, 1, 1, 3, 4 }, { 2, 1, 0, 5, 6 }, { 2, 0, 2, 7, 8 }, { 0, 0, 2, 0, 1 }, { 3, 0, 0, 0, 1 }, { 0, 0, 3, 0, 1 }, { 0, 2, 0, 0, 1 }, { 2, 1, 1, 15, 14 } };
    say("nothing: %x %x %x %x", esp_phy_set_ant(NULL), esp_phy_get_ant(NULL), esp_phy_set_ant_gpio(NULL), esp_phy_get_ant_gpio(NULL));
    for (int used = 0; used < 2; used++) {
        if (used) phy_set_modem_flag(PHY_MODEM_BT);
        for (int i = 0; i < 9; i++) {
            esp_err_t answer = esp_phy_set_ant(&sets[i]);
            memset(&got, 0xEE, sizeof(got));
            esp_phy_get_ant(&got);
            say("antennas %d: %x, %d %d %d %d %d, wait %d", i, answer, got.rx_ant_mode, got.rx_ant_default, got.tx_ant_mode, got.enabled_ant0, got.enabled_ant1, phy_ant_need_update());
            phy_ant_update();
            if (i % 2) phy_ant_clr_update_flag();
        }
    }
    phy_clr_modem_flag(PHY_MODEM_BT);
    esp_phy_ant_gpio_config_t pins = { .gpio_cfg = { { 1, 21 }, { 0, 5 }, { 1, 22 }, { 1, 33 } } }, now;
    esp_err_t a = esp_phy_set_ant_gpio(&pins), b = esp_phy_get_ant_gpio(&now);
    say("pins: %x %x %08lx", a, b, (long)crc(&now, 4));
    for (int i = 0; i < 40; i++) { pins.gpio_cfg[3].gpio_num = i; if (i == 1 || i == 3 || (i > 5 && i < 12)) continue; say("pin %d: %x", i, esp_phy_set_ant_gpio(&pins)); }
}

static void users(void)
{
    for (int i = 0; i < 8; i++) { phy_set_modem_flag(i); say("users %d: %d, %d %d %d", i, phy_get_modem_flag(), phy_enabled_modem_contains(1), phy_enabled_modem_contains(2), phy_enabled_modem_contains(4)); phy_clr_modem_flag(i & 5); say("left %d", phy_get_modem_flag()); phy_clr_modem_flag(7); }
    say("tuning with nobody"); phy_track_pll();
    phy_set_modem_flag(PHY_MODEM_WIFI);
    vTaskDelay(pdMS_TO_TICKS(1100));
    say("tuning"); phy_track_pll(); say("again at once"); phy_track_pll();
    vTaskDelay(pdMS_TO_TICKS(1100));
    say("tuning a second later"); phy_track_pll();
    phy_clr_modem_flag(PHY_MODEM_WIFI);
    phy_track_pll_init(); vTaskDelay(pdMS_TO_TICKS(1500)); phy_track_pll_deinit();
    phy_set_modem_flag(PHY_MODEM_WIFI);
    say("by the timer"); phy_track_pll_init(); vTaskDelay(pdMS_TO_TICKS(1500)); phy_track_pll_deinit();
    phy_clr_modem_flag(PHY_MODEM_WIFI);
}

static uint32_t late;
static int on_time(uint32_t micros) { late = micros; return 0; }
static void radio(void)
{
    esp_phy_calibration_data_t *c = calloc(1, sizeof(*c));
    say("no NVS: %x %x %x", esp_phy_load_cal_data_from_nvs(c), esp_phy_store_cal_data_to_nvs(c), esp_phy_erase_cal_data_in_nvs());
    nvs_flash_erase(); nvs_flash_init();
    say("empty: %x", esp_phy_load_cal_data_from_nvs(c));
    for (int i = 0; i < sizeof(*c); i++) ((uint8_t *)c)[i] = i * 3;
    static const struct { const char *name; int at; } saves[] = { { "nvs_open", 1 }, { "nvs_set_blob", 1 }, { "nvs_set_blob", 2 }, { "nvs_set_u32", 1 }, { "nvs_commit", 1 } },
        loads[] = { { "nvs_open", 1 }, { "nvs_get_u32", 1 }, { "nvs_get_blob", 1 }, { "nvs_get_blob", 2 } }, erases[] = { { "nvs_open", 1 }, { "nvs_erase_all", 1 }, { "nvs_commit", 1 } };
    for (int i = 0; i < 5; i++) { answer_with(saves[i].name, saves[i].at, 0x1105); say("save without %s %d: %x", saves[i].name, saves[i].at, esp_phy_store_cal_data_to_nvs(c)); say("then: %x", esp_phy_load_cal_data_from_nvs(c)); }
    say("save: %x", esp_phy_store_cal_data_to_nvs(c));
    uint32_t before = crc(c, sizeof(*c));
    memset(c, 0, sizeof(*c));
    esp_err_t loaded = esp_phy_load_cal_data_from_nvs(c);
    say("load: %x %d", loaded, crc(c, sizeof(*c)) == before);
    for (int i = 0; i < 4; i++) { answer_with(loads[i].name, loads[i].at, 0x1102); say("load without %s %d: %x", loads[i].name, loads[i].at, esp_phy_load_cal_data_from_nvs(c)); }
    cal_version++; say("another version: %x", esp_phy_load_cal_data_from_nvs(c)); cal_version--;
    cal_version ^= 1 << 16; say("the bit that doesn't count: %x", esp_phy_load_cal_data_from_nvs(c));
    nvs_handle_t h;
    nvs_open("phy", NVS_READWRITE, &h);
    nvs_set_blob(h, "cal_mac", "\1\2\3\4\5\6", 6); say("another chip: %x", esp_phy_load_cal_data_from_nvs(c));
    nvs_set_blob(h, "cal_mac", "\1\2\3\4\5", 5); say("a short address: %x", esp_phy_load_cal_data_from_nvs(c));
    nvs_set_blob(h, "cal_mac", "\1\2\3\4\5\6\7", 7); say("a long address: %x", esp_phy_load_cal_data_from_nvs(c));
    esp_phy_store_cal_data_to_nvs(c);
    nvs_set_blob(h, "cal_data", "\1\2\3\4\5\6\7", 7); say("short data: %x", esp_phy_load_cal_data_from_nvs(c));
    nvs_close(h);
    for (int i = 0; i < 3; i++) { answer_with(erases[i].name, erases[i].at, 0x1105); say("erase without %s: %x", erases[i].name, esp_phy_erase_cal_data_in_nvs()); }
    say("erase: %x", esp_phy_erase_cal_data_in_nvs());

    /* Starting the library: with nothing kept, with it kept, and with it too old. */
    for (int i = 0; i < 4; i++) {
        answer_with(i == 2 ? "register_chipv7_phy" : "", 1, 1);
        last_reset = i == 3 ? ESP_RST_BROWNOUT : ESP_RST_POWERON;
        say("start %d", i);
        esp_phy_load_cal_and_init();
    }
    answer_with("", 0, 0);
    const esp_phy_init_data_t *d = esp_phy_get_init_data();
    say("data: %08lx", (long)(d ? crc(d, 128) : 0));
    if (d) esp_phy_release_init_data(d);

    s_wifi_mac_time_update_cb = on_time;
    int64_t now = esp_timer_get_time();
    esp_phy_enable(PHY_MODEM_WIFI);
    say("on: %d, late %d, users %d", esp_phy_rf_get_on_ts() >= now, (int)late, phy_get_modem_flag());
    esp_phy_enable(PHY_MODEM_BT); esp_phy_disable(PHY_MODEM_WIFI);
    vTaskDelay(pdMS_TO_TICKS(30));
#ifdef CONFIG_ESP_PHY_RECORD_USED_TIME
    uint64_t wifi = 0, bt = 0;
    esp_err_t a = phy_query_used_time(&wifi, PHY_MODEM_WIFI), b = phy_query_used_time(&bt, PHY_MODEM_BT);
    say("used: %x %x, %d %d", a, b, wifi < 20000, bt >= 19000 && bt < 90000);
    say("used by nobody: %x %x %x %x %x", phy_query_used_time(&wifi, 0), phy_query_used_time(&wifi, 3), phy_query_used_time(&wifi, 8), phy_clear_used_time(5), phy_clear_used_time(16));
    a = phy_clear_used_time(PHY_MODEM_BT); b = phy_query_used_time(&bt, PHY_MODEM_BT);
    say("forgotten: %x %x %d", a, b, bt < 20000);
    phy_clear_used_time(PHY_MODEM_WIFI); phy_query_used_time(&wifi, PHY_MODEM_WIFI);
    say("forgotten: %d", (int)wifi);
#endif
    esp_phy_disable(PHY_MODEM_BT);
#ifdef CONFIG_ESP_PHY_RECORD_USED_TIME
    phy_query_used_time(&bt, PHY_MODEM_BT); uint64_t later; vTaskDelay(3); phy_query_used_time(&later, PHY_MODEM_BT);
    say("off: %d", bt == later);
#endif
    vTaskDelay(pdMS_TO_TICKS(50));
    esp_phy_ant_config_t one = { 1, 0, 1, 2, 3 };
    esp_phy_set_ant(&one);
    esp_phy_enable(PHY_MODEM_WIFI);
    say("on again, late by %s", late >= 45000 && late < 120000 ? "50 ms" : "something else");
    esp_phy_disable(PHY_MODEM_WIFI);
    say("domain"); esp_wifi_bt_power_domain_on(); esp_wifi_power_domain_on(); esp_wifi_power_domain_off(); esp_wifi_bt_power_domain_off();
    esp_wifi_bt_power_domain_on(); esp_wifi_bt_power_domain_off();
    esp_phy_modem_init(); esp_phy_modem_deinit();
    free(c);
}

#ifdef CONFIG_ESP_PHY_MULTIPLE_INIT_DATA_BIN
static void countries(void)
{
    static const char *all[] = { "CN", "CN", "US", "JP", "ZZ", "01", "DE", "FR", "US", "GB", "KR", "TW", "BR", "MX", "NZ", "IN", "HK", "AU", "CA", "XX" };
    for (int i = 0; i < 20; i++) say("country %s: %x", all[i], esp_phy_update_country_info(all[i]));
    for (int type = 0; type < 15; type++) say("rules %d: %x", type, esp_phy_update_init_data(type));
    answer_with("esp_phy_apply_phy_init_data", 1, -1); say("rules the radio refuses: %x", esp_phy_update_init_data(2));
    for (int at = 1; at < 5; at++) { answer_with("malloc", at, 0); say("without memory %d: %x", at, esp_phy_update_init_data(1 + at % 3)); }
#ifndef CONFIG_ESP_PHY_MULTIPLE_INIT_DATA_BIN_EMBED
    for (int at = 1; at < 5; at++) { answer_with("esp_partition_read", at, 0x103); say("without its read %d: %x", at, esp_phy_update_init_data(1 + at % 3)); }
    answer_with("", 0, 0);
    /* A byte changed in each part. */
    const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_PHY, NULL);
    uint8_t *whole = malloc(4096);
    esp_partition_read(p, 0, whole, 4096);
    static const int places[] = { 0, 7, 137, 143, 144, 148, 152, 154, 160, 175, 176, 400, 176 + 126 };
    for (int i = 0; i < 13; i++) {
        whole[places[i]] ^= 1;
        esp_partition_erase_range(p, 0, 4096); esp_partition_write(p, 0, whole, 4096);
        const esp_phy_init_data_t *d = esp_phy_get_init_data();
        say("byte %d changed: %d %x", places[i], d != NULL, esp_phy_update_init_data(1 + i % 3));
        if (d) esp_phy_release_init_data(d);
        whole[places[i]] ^= 1;
    }
    esp_partition_erase_range(p, 0, 4096); esp_partition_write(p, 0, whole, 4096);
    free(whole);
#endif
    answer_with("malloc", 1, 0); say("no memory for the data: %d", esp_phy_get_init_data() != NULL);
    answer_with("", 0, 0);
}
#endif
#if CONFIG_ESP_PHY_DEFAULT_INIT_IF_INVALID
static void restoring(void)
{
    const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_PHY, NULL);
    for (int i = 0; i < 5; i++) {
        esp_partition_erase_range(p, 0, 4096);
        answer_with(i == 1 ? "esp_partition_erase_range" : i == 2 ? "esp_partition_write" : i == 3 ? "esp_partition_read" : i == 4 ? "malloc" : "", 1, 0x105);
        for (int again = 0; again < 2; again++) { const esp_phy_init_data_t *d = esp_phy_get_init_data(); say("restored %d: %08lx", i, (long)(d ? crc(d, 128) : 0)); if (d) esp_phy_release_init_data(d); }
    }
}
#endif

static void starting(void)
{
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    say("not started: %x", esp_wifi_deinit());
    static const struct { const char *name; int with; } wrongs[] = { { "esp_wifi_init_internal", 0x101 }, { "esp_supplicant_init", 0x3001 }, { "esp_wifi_deinit_internal", 0x3002 } };
    for (int i = 0; i < 3; i++) { answer_with(wrongs[i].name, 1, wrongs[i].with); say("start without %s: %x", wrongs[i].name, esp_wifi_init(&config)); say("stop: %x", esp_wifi_deinit()); }
    say("start: %x", esp_wifi_init(&config)); say("again: %x", esp_wifi_init(&config));
    say("time: %d", s_wifi_mac_time_update_cb == (void *)esp_wifi_internal_update_mac_time);
#ifdef CONFIG_PM_ENABLE
    wifi_apb80m_request(); wifi_apb80m_release();
#endif
    say("connect %x, disconnect %x", esp_wifi_connect(), esp_wifi_disconnect());
    is_running = 1; say("stop while it runs: %x", esp_wifi_deinit()); is_running = 0;
    answer_with("esp_wifi_internal_reg_rxcb", 2, 1); say("stop: %x", esp_wifi_deinit());
    say("event base: %s", WIFI_EVENT);
}

static void got(const char *name, esp_netif_t *n)
{
    uint8_t mac[6];
    esp_netif_get_mac(n, mac);
    say("%s: up %d, flags %x, %02x%02x%02x, key %s, priority %d", name, esp_netif_is_netif_up(n), esp_netif_get_flags(n), mac[0], mac[1], mac[5], esp_netif_get_ifkey(n), esp_netif_get_route_prio(n));
}
static void post(int id, const char *name)
{
    static union { wifi_event_sta_connected_t c; uint8_t b[64]; } data;
    say("event %s", name);
    esp_event_post(WIFI_EVENT, id, &data, sizeof(data), portMAX_DELAY);
    vTaskDelay(5);
}
static void interfaces(void)
{
    esp_netif_init(); esp_event_loop_create_default();
    say("nothing: %x", esp_netif_attach_wifi_station(NULL));
    for (int at = 1; at <= 8; at++) { answer_with("esp_event_handler_register", at, 0x101); say("handlers without %d: %x", at, esp_wifi_set_default_wifi_sta_handlers()); if (answers_at > 0) say("not asked"); }
    answer_with("esp_register_shutdown_handler", 1, 0x101); say("handlers without the last: %x", esp_wifi_set_default_wifi_nan_handlers());
    answer_with("", 0, 0);
    esp_netif_t *sta = esp_netif_create_default_wifi_sta();
    got("station", sta);
    esp_netif_t *all[2] = { sta, NULL };
#ifdef CONFIG_ESP_WIFI_SOFTAP_SUPPORT
    all[1] = esp_netif_create_default_wifi_ap();
    got("access point", all[1]);
#endif
    static const struct { int id; const char *name; } events[] = { { WIFI_EVENT_STA_START, "station start" }, { WIFI_EVENT_STA_CONNECTED, "station connected" }, { WIFI_EVENT_STA_DISCONNECTED, "station disconnected" }, { WIFI_EVENT_STA_STOP, "station stop" },
        { WIFI_EVENT_AP_START, "access point start" }, { WIFI_EVENT_AP_STOP, "access point stop" } };
    static const char *fails[] = { "", "esp_wifi_get_mac", "esp_wifi_internal_reg_rxcb", "esp_wifi_internal_reg_netstack_buf_cb" };
    for (int f = 0; f < 4; f++) for (int e = 0; e < 6; e++) { answer_with(fails[f], 1, 0x3007); post(events[e].id, events[e].name); for (int i = 0; i < 2; i++) if (all[i]) got("  then", all[i]); }
    answer_with("esp_wifi_internal_set_sta_ip", 2, 7);
    for (int i = 0; i < 2; i++) { ip_event_got_ip_t ip = { .esp_netif = sta }; esp_event_post(IP_EVENT, IP_EVENT_STA_GOT_IP, &ip, sizeof(ip), portMAX_DELAY); vTaskDelay(5); }

    wifi_netif_driver_t d = esp_netif_get_io_driver(sta);
    uint8_t mac[6];
    answer_with("", 0, 0);
    say("driver: %x %x %x %d %d", esp_wifi_get_if_mac(d, mac), esp_wifi_get_if_mac(NULL, mac), esp_wifi_get_if_mac(d, NULL), esp_wifi_is_if_ready_when_started(d), esp_wifi_is_if_ready_when_started(NULL));
    say("driver: %x %x %x %x", esp_wifi_register_if_rxcb(NULL, esp_netif_receive, sta), esp_wifi_register_if_rxcb(d, NULL, sta), esp_wifi_register_if_rxcb(d, esp_netif_receive, NULL), esp_wifi_register_if_rxcb(d, esp_netif_receive, sta));
    esp_log_level_set("wifi_netif", ESP_LOG_NONE); /* this one prints addresses */
    say("driver of another: %x", esp_wifi_register_if_rxcb(d, esp_netif_receive, mac));
    esp_log_level_set("wifi_netif", CONFIG_LOG_DEFAULT_LEVEL);
    wifi_netif_driver_t odd = esp_wifi_create_if_driver(2);
    ((void **)odd)[1] = sta;
    say("a third interface: %x %d", esp_wifi_register_if_rxcb(odd, esp_netif_receive, sta), esp_wifi_is_if_ready_when_started(odd));
    esp_wifi_destroy_if_driver(odd); esp_wifi_destroy_if_driver(NULL);
    answer_with("malloc", 1, 0); say("driver without memory: %p", esp_wifi_create_if_driver(0));
    answer_with("", 0, 0);

    /* Packets, both ways. */
    static uint8_t packet[60];
    say("sent: %x", esp_netif_transmit(sta, packet, 60)); say("sent: %x", esp_netif_transmit_wrap(sta, packet, 59, NULL));
    answer_with("esp_wifi_internal_tx", 1, 0x101); say("not sent: %x", esp_netif_transmit(sta, packet, 60));
    for (int i = 0; i < 3; i++) if (receivers[i]) say("received by %d: %x", i, receivers[i](packet, 60, packet));
    vTaskDelay(3);
    esp_netif_free_rx_buffer(sta, packet); esp_netif_free_rx_buffer(sta, NULL);

    say("destroy"); esp_netif_destroy_default_wifi(sta); if (all[1]) esp_netif_destroy_default_wifi(all[1]);
    esp_netif_destroy_default_wifi(NULL);
    post(WIFI_EVENT_STA_START, "with nobody");
    esp_netif_inherent_config_t own = ESP_NETIF_INHERENT_DEFAULT_WIFI_STA();
    own.if_key = "OWN";
    for (int i = -1; i < 3; i++) { esp_netif_t *n = esp_netif_create_wifi(i, &own); say("own %d: %d", i, n != NULL); if (n) { got("own", n); post(WIFI_EVENT_STA_START, "without handlers"); esp_netif_destroy_default_wifi(n); } }
#ifdef CONFIG_ESP_WIFI_SOFTAP_SUPPORT
    esp_netif_t *a = NULL, *b = NULL;
    esp_err_t made = esp_netif_create_default_wifi_mesh_netifs(&a, &b);
    say("mesh: %x", made); got("mesh station", a); got("mesh access point", b);
    esp_netif_destroy_default_wifi(a); esp_netif_destroy_default_wifi(b);
#endif
}

void app_main(void)
{
    say("levels: %d %d %d %d", esp_log_level_get("wifi"), esp_log_level_get("mesh"), esp_log_level_get("smartconfig"), esp_log_level_get("ESPNOW"));
    traces = true;
    printing();
    lines();
    antennas();
    users();
#if CONFIG_ESP_PHY_DEFAULT_INIT_IF_INVALID
    restoring();
#endif
    radio();
#ifdef CONFIG_ESP_PHY_MULTIPLE_INIT_DATA_BIN
    countries();
#endif
    starting();
    interfaces();
    traces = false;
    printf("all cases done\n");
}
