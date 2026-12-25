# What the port has no code for keeps C's file. The first line is options lwIP's own structures change with.
foreach(option LWIP_IPV6_AUTOCONFIG LWIP_IPV6_DHCP6 LWIP_NETIF_STATUS_CALLBACK LWIP_PPP_SUPPORT PPP_SUPPORT
               ESP_NETIF_BRIDGE_EN LWIP_IPV4_NAPT ESP_NETIF_LOOPBACK)
    if(CONFIG_${option})
        message(STATUS "Blood: esp_netif_lwip has no code for CONFIG_${option}, so it stays out")
        return()
    endif()
endforeach()
foreach(option ESP_NETIF_TCPIP_LWIP LWIP_IPV4 LWIP_IPV6 LWIP_DHCPS)
    if(NOT CONFIG_${option})
        message(STATUS "Blood: esp_netif_lwip needs CONFIG_${option}, so it stays out")
        return()
    endif()
endforeach()
if(NOT CONFIG_LWIP_IPV6_NUM_ADDRESSES EQUAL 3)
    message(STATUS "Blood: esp_netif_lwip knows a netif with three IPv6 addresses only, so it stays out")
    return()
endif()
blood_replace(COMPONENT esp_netif OBJECT esp_netif_lwip SOURCES esp_netif_lwip.c PACKAGE ${CMAKE_CURRENT_LIST_DIR}
              CONFIG ESP_NETIF_REPORT_DATA_TRAFFIC ESP_NETIF_RECEIVE_REPORT_ERRORS ESP_NETIF_SET_DNS_PER_DEFAULT_NETIF
                     ESP_NETIF_IP_LOST_TIMER_INTERVAL LWIP_TCPIP_CORE_LOCKING LWIP_ESP_GRATUITOUS_ARP LWIP_GARP_TMR_INTERVAL
                     LWIP_ESP_MLDV6_REPORT LWIP_MLDV6_TMR_INTERVAL LWIP_DHCP_DOES_ARP_CHECK LWIP_DHCP_DOES_ACD_CHECK LWIP_AUTOIP
                     LWIP_NUM_NETIF_CLIENT_DATA LWIP_DHCP_RESTORE_LAST_IP LWIP_DHCP_DISABLE_VENDOR_CLASS_ID LWIP_HOOK_TCP_ISN_DEFAULT)
