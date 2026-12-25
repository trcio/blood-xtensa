set(BLOOD_NETIF_HANDLERS_WITHOUT)
if(NOT CONFIG_LWIP_IPV6)
    set(BLOOD_NETIF_HANDLERS_WITHOUT WITHOUT esp_netif_action_join_ip6_multicast_group esp_netif_action_leave_ip6_multicast_group
        esp_netif_action_add_ip6_address esp_netif_action_remove_ip6_address)
endif()
blood_replace(COMPONENT esp_netif OBJECT esp_netif_handlers SOURCES esp_netif_handlers.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG LWIP_IPV4 LWIP_IPV6 ${BLOOD_NETIF_HANDLERS_WITHOUT})
