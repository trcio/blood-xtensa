/* The calls the ports make. Those to Espressif's radio libraries end here, with the answer the case has set. The others go on, unless it wants them to fail. */
#include "calls.h"

uint32_t crc(const void *data, size_t bytes)
{
    uint32_t c = ~0u;
    for (const uint8_t *p = data; bytes--; p++) { c ^= *p; for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320 : 0); }
    return ~c;
}
bool traces;
int answers_at, answers_with, is_running, cal_version = 0x11234;
const char *answers_for = "";
esp_reset_reason_t last_reset = ESP_RST_POWERON;
wifi_rxcb_t receivers[3];

/* The answer of the call the case names, the first time or later. */
static int answer(const char *name) { return !strcmp(name, answers_for) && --answers_at == 0 ? answers_with : 0; }
static bool fails(const char *name, int *with) { if (strcmp(name, answers_for) || --answers_at) return false; *with = answers_with; return true; }

char *__wrap_get_phy_version_str(void)
{
    if (traces) say("  get_phy_version_str");
    return "the version";
}
int __wrap_register_chipv7_phy(const esp_phy_init_data_t *d, esp_phy_calibration_data_t *c, esp_phy_calibration_mode_t m)
{
    if (traces) say("  register_chipv7_phy(%08lx, %02x:%02x:%02x:%02x:%02x:%02x %08lx, %d)", (long)crc(d, 128), c->mac[0], c->mac[1], c->mac[2], c->mac[3], c->mac[4], c->mac[5], (long)crc(c, sizeof(*c)), m);
    return answer("register_chipv7_phy");
}
uint32_t __wrap_phy_get_rf_cal_version(void)
{
    if (traces) say("  phy_get_rf_cal_version");
    return cal_version;
}
void __wrap_phy_wakeup_init(void)
{
    if (traces) say("  phy_wakeup_init");
}
void __wrap_phy_close_rf(void)
{
    if (traces) say("  phy_close_rf");
}
void __wrap_coex_bt_high_prio(void)
{
    if (traces) say("  coex_bt_high_prio");
}
int __wrap_esp_phy_apply_phy_init_data(const uint8_t *d)
{
    if (traces) say("  esp_phy_apply_phy_init_data(%08lx)", (long)crc(d, 128));
    return answer("esp_phy_apply_phy_init_data");
}
void __wrap_ant_dft_cfg(bool a)
{
    if (traces) say("  ant_dft_cfg(%d)", a);
}
void __wrap_ant_tx_cfg(uint8_t a)
{
    if (traces) say("  ant_tx_cfg(%d)", a);
}
void __wrap_ant_rx_cfg(bool a, uint8_t b, uint8_t c)
{
    if (traces) say("  ant_rx_cfg(%d, %d, %d)", a, b, c);
}
void __wrap_phy_param_track_tot(bool a, bool b)
{
    if (traces) say("  phy_param_track_tot(%d, %d)", a, b);
}
void __wrap_wifi_bt_common_module_enable(void)
{
    if (traces) say("  wifi_bt_common_module_enable");
}
void __wrap_wifi_bt_common_module_disable(void)
{
    if (traces) say("  wifi_bt_common_module_disable");
}
esp_err_t __wrap_esp_deep_sleep_register_phy_hook(void *f)
{
    if (traces) say("  esp_deep_sleep_register_phy_hook(%d)", f == (void *)phy_close_rf);
    return ESP_OK;
}
void __wrap_sar_periph_ctrl_pwdet_power_acquire(void)
{
    if (traces) say("  sar_periph_ctrl_pwdet_power_acquire");
}
void __wrap_sar_periph_ctrl_pwdet_power_release(void)
{
    if (traces) say("  sar_periph_ctrl_pwdet_power_release");
}
esp_reset_reason_t __wrap_esp_reset_reason(void)
{
    if (traces) say("  esp_reset_reason");
    return last_reset;
}
esp_err_t __wrap_esp_wifi_init_internal(const wifi_init_config_t *c)
{
    if (traces) say("  esp_wifi_init_internal(%08lx)", (long)c->magic);
    return answer("esp_wifi_init_internal");
}
esp_err_t __wrap_esp_wifi_deinit_internal(void)
{
    if (traces) say("  esp_wifi_deinit_internal");
    return answer("esp_wifi_deinit_internal");
}
uint8_t __wrap_esp_wifi_get_user_init_flag_internal(void)
{
    if (traces) say("  esp_wifi_get_user_init_flag_internal");
    return is_running;
}
esp_err_t __wrap_esp_wifi_connect_internal(void)
{
    if (traces) say("  esp_wifi_connect_internal");
    return 0x111;
}
esp_err_t __wrap_esp_wifi_disconnect_internal(void)
{
    if (traces) say("  esp_wifi_disconnect_internal");
    return 0x222;
}
esp_err_t __wrap_esp_wifi_internal_reg_rxcb(wifi_interface_t i, wifi_rxcb_t f)
{
    if (traces) say("  esp_wifi_internal_reg_rxcb(%d, %s)", i, f ? "set" : "0");
    return (i < 3 ? receivers[i] = f : 0, answer("esp_wifi_internal_reg_rxcb"));
}
esp_err_t __wrap_esp_wifi_internal_set_log_level(wifi_log_level_t l)
{
    if (traces) say("  esp_wifi_internal_set_log_level(%d)", l);
    return ESP_OK;
}
void __wrap_esp_wifi_set_sleep_min_active_time(uint32_t t)
{
    if (traces) say("  esp_wifi_set_sleep_min_active_time(%lu)", (long)t);
}
void __wrap_esp_wifi_set_keep_alive_time(uint32_t t)
{
    if (traces) say("  esp_wifi_set_keep_alive_time(%lu)", (long)t);
}
void __wrap_esp_wifi_set_sleep_wait_broadcast_data_time(uint32_t t)
{
    if (traces) say("  esp_wifi_set_sleep_wait_broadcast_data_time(%lu)", (long)t);
}
int __wrap_esp_supplicant_init(void)
{
    if (traces) say("  esp_supplicant_init");
    return answer("esp_supplicant_init");
}
int __wrap_esp_supplicant_deinit(void)
{
    if (traces) say("  esp_supplicant_deinit");
    return 0;
}
esp_err_t __wrap_coex_init(void)
{
    if (traces) say("  coex_init");
    return ESP_OK;
}
esp_err_t __wrap_esp_wifi_get_mac(wifi_interface_t i, uint8_t *m)
{
    if (traces) say("  esp_wifi_get_mac(%d)", i);
    return (memcpy(m, "\2abcde", 6), answer("esp_wifi_get_mac"));
}
int __wrap_esp_wifi_internal_tx(wifi_interface_t i, void *b, uint16_t n)
{
    if (traces) say("  esp_wifi_internal_tx(%d, %d)", i, n);
    return answer("esp_wifi_internal_tx");
}
void __wrap_esp_wifi_internal_free_rx_buffer(void *b)
{
    if (traces) say("  esp_wifi_internal_free_rx_buffer");
}
esp_err_t __wrap_esp_wifi_internal_reg_netstack_buf_cb(void *a, void *b)
{
    if (traces) say("  esp_wifi_internal_reg_netstack_buf_cb(%d, %d)", a == esp_netif_netstack_buf_ref, b == esp_netif_netstack_buf_free);
    return answer("esp_wifi_internal_reg_netstack_buf_cb");
}
esp_err_t __wrap_esp_wifi_internal_set_sta_ip(void)
{
    if (traces) say("  esp_wifi_internal_set_sta_ip");
    return answer("esp_wifi_internal_set_sta_ip");
}
esp_err_t __real_nvs_open(const char *n, nvs_open_mode_t m, nvs_handle_t *h);
esp_err_t __wrap_nvs_open(const char *n, nvs_open_mode_t m, nvs_handle_t *h)
{
    if (traces) say("  nvs_open(%s, %d)", n, m);
    int with;
    return fails("nvs_open", &with) ? with : __real_nvs_open(n, m, h);
}
esp_err_t __real_nvs_get_u32(nvs_handle_t h, const char *k, uint32_t *v);
esp_err_t __wrap_nvs_get_u32(nvs_handle_t h, const char *k, uint32_t *v)
{
    if (traces) say("  nvs_get_u32(%s)", k);
    int with;
    return fails("nvs_get_u32", &with) ? with : __real_nvs_get_u32(h, k, v);
}
esp_err_t __real_nvs_get_blob(nvs_handle_t h, const char *k, void *v, size_t *n);
esp_err_t __wrap_nvs_get_blob(nvs_handle_t h, const char *k, void *v, size_t *n)
{
    if (traces) say("  nvs_get_blob(%s, %d)", k, (int)*n);
    int with;
    return fails("nvs_get_blob", &with) ? with : __real_nvs_get_blob(h, k, v, n);
}
esp_err_t __real_nvs_set_u32(nvs_handle_t h, const char *k, uint32_t v);
esp_err_t __wrap_nvs_set_u32(nvs_handle_t h, const char *k, uint32_t v)
{
    if (traces) say("  nvs_set_u32(%s, %lx)", k, (long)v);
    int with;
    return fails("nvs_set_u32", &with) ? with : __real_nvs_set_u32(h, k, v);
}
esp_err_t __real_nvs_set_blob(nvs_handle_t h, const char *k, const void *v, size_t n);
esp_err_t __wrap_nvs_set_blob(nvs_handle_t h, const char *k, const void *v, size_t n)
{
    if (traces) say("  nvs_set_blob(%s, %d, %08lx)", k, (int)n, (long)crc(v, n));
    int with;
    return fails("nvs_set_blob", &with) ? with : __real_nvs_set_blob(h, k, v, n);
}
esp_err_t __real_nvs_erase_all(nvs_handle_t h);
esp_err_t __wrap_nvs_erase_all(nvs_handle_t h)
{
    if (traces) say("  nvs_erase_all");
    int with;
    return fails("nvs_erase_all", &with) ? with : __real_nvs_erase_all(h);
}
esp_err_t __real_nvs_commit(nvs_handle_t h);
esp_err_t __wrap_nvs_commit(nvs_handle_t h)
{
    if (traces) say("  nvs_commit");
    int with;
    return fails("nvs_commit", &with) ? with : __real_nvs_commit(h);
}
esp_err_t __real_esp_partition_read(const esp_partition_t *p, size_t a, void *o, size_t n);
esp_err_t __wrap_esp_partition_read(const esp_partition_t *p, size_t a, void *o, size_t n)
{
    if (traces) say("  esp_partition_read(%s, %x, %d)", p->label, (int)a, (int)n);
    int with;
    return fails("esp_partition_read", &with) ? with : __real_esp_partition_read(p, a, o, n);
}
esp_err_t __real_esp_partition_write(const esp_partition_t *p, size_t a, const void *o, size_t n);
esp_err_t __wrap_esp_partition_write(const esp_partition_t *p, size_t a, const void *o, size_t n)
{
    if (traces) say("  esp_partition_write(%s, %x, %d, %08lx)", p->label, (int)a, (int)n, (long)crc(o, n));
    int with;
    return fails("esp_partition_write", &with) ? with : __real_esp_partition_write(p, a, o, n);
}
esp_err_t __real_esp_partition_erase_range(const esp_partition_t *p, size_t a, size_t n);
esp_err_t __wrap_esp_partition_erase_range(const esp_partition_t *p, size_t a, size_t n)
{
    if (traces) say("  esp_partition_erase_range(%s, %x, %d)", p->label, (int)a, (int)n);
    int with;
    return fails("esp_partition_erase_range", &with) ? with : __real_esp_partition_erase_range(p, a, n);
}
esp_err_t __real_esp_event_handler_register(esp_event_base_t b, int32_t i, esp_event_handler_t f, void *a);
esp_err_t __wrap_esp_event_handler_register(esp_event_base_t b, int32_t i, esp_event_handler_t f, void *a)
{
    if (traces) say("  esp_event_handler_register(%s, %d)", b, (int)i);
    int with;
    return fails("esp_event_handler_register", &with) ? with : __real_esp_event_handler_register(b, i, f, a);
}
esp_err_t __real_esp_event_handler_unregister(esp_event_base_t b, int32_t i, esp_event_handler_t f);
esp_err_t __wrap_esp_event_handler_unregister(esp_event_base_t b, int32_t i, esp_event_handler_t f)
{
    if (traces) say("  esp_event_handler_unregister(%s, %d)", b, (int)i);
    int with;
    return fails("esp_event_handler_unregister", &with) ? with : __real_esp_event_handler_unregister(b, i, f);
}
esp_err_t __real_esp_register_shutdown_handler(shutdown_handler_t f);
esp_err_t __wrap_esp_register_shutdown_handler(shutdown_handler_t f)
{
    if (traces) say("  esp_register_shutdown_handler(%d)", f == (void *)esp_wifi_stop);
    int with;
    return fails("esp_register_shutdown_handler", &with) ? with : __real_esp_register_shutdown_handler(f);
}
esp_err_t __real_esp_unregister_shutdown_handler(shutdown_handler_t f);
esp_err_t __wrap_esp_unregister_shutdown_handler(shutdown_handler_t f)
{
    if (traces) say("  esp_unregister_shutdown_handler(%d)", f == (void *)esp_wifi_stop);
    int with;
    return fails("esp_unregister_shutdown_handler", &with) ? with : __real_esp_unregister_shutdown_handler(f);
}
esp_err_t __real_gpio_config(const gpio_config_t *c);
esp_err_t __wrap_gpio_config(const gpio_config_t *c)
{
    if (traces) say("  gpio_config(%llx, %d, %d, %d, %d)", c->pin_bit_mask, c->mode, c->pull_up_en, c->pull_down_en, c->intr_type);
    int with;
    return fails("gpio_config", &with) ? with : __real_gpio_config(c);
}
void *__real_heap_caps_malloc_default(size_t n);
void *__wrap_heap_caps_malloc_default(size_t n) { int with; return traces && fails("malloc", &with) ? NULL : __real_heap_caps_malloc_default(n); }
int __real_esp_rom_get_reset_reason(int core);
