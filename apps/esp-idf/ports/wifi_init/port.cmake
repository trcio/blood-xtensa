if(NOT CONFIG_ESP_WIFI_ENABLED OR NOT CONFIG_IDF_TARGET_ESP32)
    message(STATUS "Blood: wifi_init is for the ESP32's Wi-Fi, so it stays out")
    return()
endif()
foreach(option ESP_WIFI_NAN_ENABLE ESP_WIFI_ENABLE_ROAMING_APP ESP_WIFI_FTM_ENABLE ESP_WIFI_SLP_BEACON_LOST_OPT MAC_BB_PD ESP_WIFI_ENHANCED_LIGHT_SLEEP)
    if(CONFIG_${option})
        message(STATUS "Blood: wifi_init has no code for CONFIG_${option}, so it stays out")
        return()
    endif()
endforeach()
set(BLOOD_WIFI_INIT_WITHOUT)
if(NOT CONFIG_PM_ENABLE)
    list(APPEND BLOOD_WIFI_INIT_WITHOUT wifi_apb80m_request wifi_apb80m_release blood_wifi_lock)
endif()
if(CONFIG_ESP_WIFI_SLP_SAMPLE_BEACON_FEATURE)
    list(APPEND BLOOD_WIFI_INIT_WITHOUT pm_beacon_offset_funcs_init)
endif()
if(CONFIG_ESP_WIFI_SOFTAP_SUPPORT)
    list(APPEND BLOOD_WIFI_INIT_WITHOUT net80211_softap_funcs_init ieee80211_ap_try_sa_query ieee80211_ap_sa_query_timeout add_mic_ie_bip
         ieee80211_free_beacon_eb ieee80211_pwrsave cnx_node_remove ieee80211_set_tim ieee80211_is_bufferable_mmpdu cnx_node_leave
         ieee80211_beacon_construct ieee80211_assoc_resp_construct ieee80211_alloc_proberesp hostap_query_mac_in_list hostap_add_in_mac_list
         hostap_del_mac_info_from_list create_new_bss_for_sa_query_failed_sta)
endif()
blood_replace(COMPONENT esp_wifi OBJECT wifi_init SOURCES wifi_init.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG PM_ENABLE ESP_PHY_ENABLED SW_COEXIST_ENABLE EXTERNAL_COEX_ENABLE SPIRAM SPIRAM_IGNORE_NOTFOUND SPIRAM_TRY_ALLOCATE_WIFI_LWIP
                     ESP_WIFI_CACHE_TX_BUFFER_NUM ESP_WIFI_IRAM_OPT ESP_WIFI_RX_IRAM_OPT ESP_WIFI_SLP_IRAM_OPT ESP_WIFI_RX_BA_WIN
                     ESP_WIFI_SLP_DEFAULT_MIN_ACTIVE_TIME ESP_WIFI_SLP_DEFAULT_MAX_ACTIVE_TIME ESP_WIFI_SLP_DEFAULT_WAIT_BROADCAST_DATA_TIME
                     ESP_NETIF_TCPIP_LWIP LWIP_TCP_ACCEPTMBOX_SIZE LWIP_TCPIP_RECVMBOX_SIZE LWIP_UDP_RECVMBOX_SIZE LWIP_TCP_RECVMBOX_SIZE
                     LWIP_TCP_SND_BUF_DEFAULT LWIP_TCP_WND_DEFAULT LWIP_TCP_MSS LWIP_IRAM_OPTIMIZATION
              WITHOUT ${BLOOD_WIFI_INIT_WITHOUT})
