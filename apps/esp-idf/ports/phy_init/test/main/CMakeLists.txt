idf_component_register(SRCS "main.c" "calls.c"
                       PRIV_REQUIRES esp_timer esp_wifi esp_phy nvs_flash esp_event esp_netif esp_partition esp_driver_gpio esp_system wpa_supplicant)
target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers -Wno-int-to-pointer-cast)
foreach(name get_phy_version_str register_chipv7_phy phy_get_rf_cal_version phy_wakeup_init phy_close_rf coex_bt_high_prio
             esp_phy_apply_phy_init_data ant_dft_cfg ant_tx_cfg ant_rx_cfg phy_param_track_tot wifi_bt_common_module_enable
             wifi_bt_common_module_disable esp_deep_sleep_register_phy_hook sar_periph_ctrl_pwdet_power_acquire sar_periph_ctrl_pwdet_power_release esp_reset_reason esp_wifi_init_internal
             esp_wifi_deinit_internal esp_wifi_get_user_init_flag_internal esp_wifi_connect_internal esp_wifi_disconnect_internal esp_wifi_internal_reg_rxcb esp_wifi_internal_set_log_level
             esp_wifi_set_sleep_min_active_time esp_wifi_set_keep_alive_time esp_wifi_set_sleep_wait_broadcast_data_time esp_supplicant_init esp_supplicant_deinit coex_init
             esp_wifi_get_mac esp_wifi_internal_tx esp_wifi_internal_free_rx_buffer esp_wifi_internal_reg_netstack_buf_cb esp_wifi_internal_set_sta_ip nvs_open
             nvs_get_u32 nvs_get_blob nvs_set_u32 nvs_set_blob nvs_erase_all nvs_commit
             esp_partition_read esp_partition_write esp_partition_erase_range esp_event_handler_register esp_event_handler_unregister esp_register_shutdown_handler
             esp_unregister_shutdown_handler gpio_config heap_caps_malloc_default)
    target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=${name}")
endforeach()
