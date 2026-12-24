/* The C types and constants esp_adapter.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#include "esp_phy_init.h"
#include "esp_private/wifi_os_adapter.h"
#include "esp_private/wifi.h"
#include "esp_private/periph_ctrl.h"
#include "private/esp_coexist_internal.h"

const uint32_t blood_static_queue_bytes = sizeof(StaticQueue_t);

#define AT(field, word) _Static_assert(offsetof(wifi_osi_funcs_t, field) == 4 * (word), #field)
AT(_version, 0);
AT(_env_is_chip, 1);
AT(_set_intr, 2);
AT(_clear_intr, 3);
AT(_set_isr, 4);
AT(_ints_on, 5);
AT(_ints_off, 6);
AT(_is_from_isr, 7);
AT(_spin_lock_create, 8);
AT(_spin_lock_delete, 9);
AT(_wifi_int_disable, 10);
AT(_wifi_int_restore, 11);
AT(_task_yield_from_isr, 12);
AT(_semphr_create, 13);
AT(_semphr_delete, 14);
AT(_semphr_take, 15);
AT(_semphr_give, 16);
AT(_wifi_thread_semphr_get, 17);
AT(_mutex_create, 18);
AT(_recursive_mutex_create, 19);
AT(_mutex_delete, 20);
AT(_mutex_lock, 21);
AT(_mutex_unlock, 22);
AT(_queue_create, 23);
AT(_queue_delete, 24);
AT(_queue_send, 25);
AT(_queue_send_from_isr, 26);
AT(_queue_send_to_back, 27);
AT(_queue_send_to_front, 28);
AT(_queue_recv, 29);
AT(_queue_msg_waiting, 30);
AT(_event_group_create, 31);
AT(_event_group_delete, 32);
AT(_event_group_set_bits, 33);
AT(_event_group_clear_bits, 34);
AT(_event_group_wait_bits, 35);
AT(_task_create_pinned_to_core, 36);
AT(_task_create, 37);
AT(_task_delete, 38);
AT(_task_delay, 39);
AT(_task_ms_to_tick, 40);
AT(_task_get_current_task, 41);
AT(_task_get_max_priority, 42);
AT(_malloc, 43);
AT(_free, 44);
AT(_event_post, 45);
AT(_get_free_heap_size, 46);
AT(_rand, 47);
AT(_dport_access_stall_other_cpu_start_wrap, 48);
AT(_dport_access_stall_other_cpu_end_wrap, 49);
AT(_wifi_apb80m_request, 50);
AT(_wifi_apb80m_release, 51);
AT(_phy_disable, 52);
AT(_phy_enable, 53);
AT(_phy_common_clock_enable, 54);
AT(_phy_common_clock_disable, 55);
AT(_phy_update_country_info, 56);
AT(_read_mac, 57);
AT(_timer_arm, 58);
AT(_timer_disarm, 59);
AT(_timer_done, 60);
AT(_timer_setfn, 61);
AT(_timer_arm_us, 62);
AT(_wifi_reset_mac, 63);
AT(_wifi_clock_enable, 64);
AT(_wifi_clock_disable, 65);
AT(_wifi_rtc_enable_iso, 66);
AT(_wifi_rtc_disable_iso, 67);
AT(_esp_timer_get_time, 68);
AT(_nvs_set_i8, 69);
AT(_nvs_get_i8, 70);
AT(_nvs_set_u8, 71);
AT(_nvs_get_u8, 72);
AT(_nvs_set_u16, 73);
AT(_nvs_get_u16, 74);
AT(_nvs_open, 75);
AT(_nvs_close, 76);
AT(_nvs_commit, 77);
AT(_nvs_set_blob, 78);
AT(_nvs_get_blob, 79);
AT(_nvs_erase_key, 80);
AT(_get_random, 81);
AT(_get_time, 82);
AT(_random, 83);
AT(_log_write, 84);
AT(_log_writev, 85);
AT(_log_timestamp, 86);
AT(_malloc_internal, 87);
AT(_realloc_internal, 88);
AT(_calloc_internal, 89);
AT(_zalloc_internal, 90);
AT(_wifi_malloc, 91);
AT(_wifi_realloc, 92);
AT(_wifi_calloc, 93);
AT(_wifi_zalloc, 94);
AT(_wifi_create_queue, 95);
AT(_wifi_delete_queue, 96);
AT(_coex_init, 97);
AT(_coex_deinit, 98);
AT(_coex_enable, 99);
AT(_coex_disable, 100);
AT(_coex_status_get, 101);
AT(_coex_condition_set, 102);
AT(_coex_wifi_request, 103);
AT(_coex_wifi_release, 104);
AT(_coex_wifi_channel_set, 105);
AT(_coex_event_duration_get, 106);
AT(_coex_pti_get, 107);
AT(_coex_schm_status_bit_clear, 108);
AT(_coex_schm_status_bit_set, 109);
AT(_coex_schm_interval_set, 110);
AT(_coex_schm_interval_get, 111);
AT(_coex_schm_curr_period_get, 112);
AT(_coex_schm_curr_phase_get, 113);
AT(_coex_schm_process_restart, 114);
AT(_coex_schm_register_cb, 115);
AT(_coex_register_start_cb, 116);
AT(_coex_schm_flexible_period_set, 117);
AT(_coex_schm_flexible_period_get, 118);
AT(_coex_schm_get_phase_by_idx, 119);
AT(_magic, 120);
_Static_assert(sizeof(wifi_osi_funcs_t) == 4 * 121, "the table");
_Static_assert(ESP_WIFI_OS_ADAPTER_VERSION == 8 && ESP_WIFI_OS_ADAPTER_MAGIC == 0xDEADBEAF, "its marks");
_Static_assert(OSI_FUNCS_TIME_BLOCKING == 0xffffffff && portMAX_DELAY == 0xffffffff, "waits");
_Static_assert(MALLOC_CAP_8BIT == 4 && MALLOC_CAP_DMA == 8 && MALLOC_CAP_SPIRAM == 1024 && MALLOC_CAP_INTERNAL == 2048 && MALLOC_CAP_DEFAULT == 4096, "heap");
_Static_assert(PERIPH_WIFI_MODULE == 25 && PHY_MODEM_WIFI == 1 && COEX_STATUS_GET_WIFI_BITMAP == 1, "modules");
#if CONFIG_FREERTOS_SMP
#define ANY_CORE 0xffffffff
#else
#define ANY_CORE 0x7fffffff
#endif
_Static_assert(configMAX_PRIORITIES == 25 && (unsigned)tskNO_AFFINITY == ANY_CORE, "tasks");
_Static_assert(queueQUEUE_TYPE_BASE == 0 && queueQUEUE_TYPE_MUTEX == 1 && queueQUEUE_TYPE_RECURSIVE_MUTEX == 4 && queueSEND_TO_FRONT == 1, "queues");
_Static_assert(offsetof(wifi_static_queue_t, storage) == 4 && sizeof(wifi_static_queue_t) == 8, "wifi_static_queue_t");
