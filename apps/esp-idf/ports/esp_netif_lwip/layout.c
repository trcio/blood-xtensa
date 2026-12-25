/* The C types and constants esp_netif_lwip.blood spells out, checked by the compiler that builds IDF, and two constants
 * the configuration sets. */
#include <stddef.h>
#include <lwip/ip_addr.h>
#include <lwip/sockets.h>
#include "lwip/esp_netif_lwip_internal.h"
#include "lwip/esp_netif_net_stack.h"
#include "esp_netif.h"
#include "private_include/esp_netif_private.h"
#include "lwip/tcpip.h"
#include "lwip/dhcp.h"
#include "lwip/priv/tcpip_priv.h"
#include "lwip/netif.h"
#include "lwip/dns.h"
#include "lwip/stats.h"
#include "netif/dhcp_state.h"
#include "dhcpserver/dhcpserver.h"
#include "dhcpserver/dhcpserver_options.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)

const unsigned blood_netif_lwip_bytes = sizeof(struct netif);
const char blood_netif_local_hostname[] = CONFIG_LWIP_LOCAL_HOSTNAME;

#ifdef CONFIG_ESP_NETIF_REPORT_DATA_TRAFFIC
#define REPORTS 4
AT(struct esp_netif_obj, tx_rx_events_enabled, 76);
#else
#define REPORTS 0
#endif
#ifdef CONFIG_ESP_NETIF_SET_DNS_PER_DEFAULT_NETIF
#define DNS 72
AT(struct esp_netif_obj, dns, 100 + REPORTS);
#else
#define DNS 0
#endif
AT(struct esp_netif_obj, mac, 0); AT(struct esp_netif_obj, ip_info, 8); AT(struct esp_netif_obj, ip_info_old, 12);
AT(struct esp_netif_obj, lwip_netif, 16); AT(struct esp_netif_obj, lwip_init_fn, 20); AT(struct esp_netif_obj, lwip_input_fn, 24);
AT(struct esp_netif_obj, netif_handle, 28); AT(struct esp_netif_obj, dhcps, 36); AT(struct esp_netif_obj, driver_handle, 40);
AT(struct esp_netif_obj, driver_transmit, 44); AT(struct esp_netif_obj, driver_transmit_wrap, 48); AT(struct esp_netif_obj, driver_free_rx_buffer, 52);
AT(struct esp_netif_obj, dhcpc_status, 56); AT(struct esp_netif_obj, dhcps_status, 60); AT(struct esp_netif_obj, timer_running, 64);
AT(struct esp_netif_obj, get_ip_event, 68); AT(struct esp_netif_obj, lost_ip_event, 72); AT(struct esp_netif_obj, flags, 76 + REPORTS);
AT(struct esp_netif_obj, hostname, 80 + REPORTS); AT(struct esp_netif_obj, if_key, 84 + REPORTS); AT(struct esp_netif_obj, if_desc, 88 + REPORTS);
AT(struct esp_netif_obj, route_prio, 92 + REPORTS); AT(struct esp_netif_obj, mldv6_report_timer_started, 96 + REPORTS);
IS(sizeof(struct esp_netif_obj), 100 + REPORTS + DNS);

#define CLIENTS (LWIP_NETIF_CLIENT_DATA_INDEX_MAX + LWIP_NUM_NETIF_CLIENT_DATA)
IS(CLIENTS, 3 + LWIP_ACD + LWIP_AUTOIP + CONFIG_LWIP_NUM_NETIF_CLIENT_DATA); IS(LWIP_NETIF_CLIENT_DATA_INDEX_DHCP, 0);
#if defined(CONFIG_LWIP_DHCP_DOES_ARP_CHECK) || defined(CONFIG_LWIP_DHCP_DOES_ACD_CHECK) || defined(CONFIG_LWIP_AUTOIP)
IS(LWIP_ACD, 1);
#else
IS(LWIP_ACD, 0);
#endif
AT(struct netif, ip_addr, 4); AT(struct netif, netmask, 28); AT(struct netif, gw, 52); AT(struct netif, ip6_addr, 76);
AT(struct netif, ip6_addr_state, 148); AT(struct netif, ip6_addr_valid_life, 152); AT(struct netif, ip6_addr_pref_life, 164);
AT(struct netif, state, 192); AT(struct netif, client_data, 196); AT(struct netif, hostname, 196 + 4 * CLIENTS);
AT(struct netif, hwaddr, 204 + 4 * CLIENTS); AT(struct netif, flags, 211 + 4 * CLIENTS); AT(struct netif, num, 214 + 4 * CLIENTS);
IS(LWIP_IPV6_NUM_ADDRESSES, 3); IS(NETIF_MAX_HWADDR_LEN, 6); IS(NETIF_FLAG_UP, 1); IS(LWIP_ESP_NETIF_DATA, 0); IS(LWIP_NETIF_HOSTNAME, 1);
IS(MIB2_STATS, 0); IS(IP_NAPT, 0); IS(LWIP_IPV6_SCOPES, 1); IS(LWIP_DNS, 1); IS(DNS_MAX_SERVERS, 3); IS(DNS_FALLBACK_SERVER_INDEX, 2);
IS(LWIP_IPV6_ADDRESS_LIFETIMES, 1); IS(ESP_IPV6_AUTOCONFIG, 0);
IS(sizeof(ip_addr_t), 24); AT(ip_addr_t, type, 20); IS(sizeof(ip6_addr_t), 20); AT(ip6_addr_t, zone, 16); IS(IPADDR_TYPE_V4, 0); IS(IPADDR_TYPE_V6, 6);
IS(sizeof(esp_ip_addr_t), 24); AT(esp_ip_addr_t, type, 20); IS(sizeof(esp_ip6_addr_t), 20); IS(ESP_IPADDR_TYPE_V4, 0); IS(ESP_IPADDR_TYPE_V6, 6);
IS(sizeof(ip4_addr_t), 4); IS(sizeof(err_t), 1);
IS(IP6_ADDR_INVALID, 0); IS(IP6_ADDR_VALID, 0x10); IS(IP6_ADDR_PREFERRED, 0x30); IS(IP6_ADDR_DEPRECATED, 0x10);
IS(sizeof(netif_ext_callback_t), 8); AT(netif_ext_callback_t, callback_fn, 0);
IS(LWIP_NSC_IPV4_SETTINGS_CHANGED | LWIP_NSC_IPV4_ADDRESS_CHANGED | LWIP_NSC_IPV4_GATEWAY_CHANGED | LWIP_NSC_IPV4_NETMASK_CHANGED, 0xF0);
IS(LWIP_NSC_IPV6_ADDR_STATE_CHANGED, 0x200);
AT(netif_ext_callback_args_t, ipv6_addr_state_changed.addr_index, 0); AT(netif_ext_callback_args_t, ipv6_addr_state_changed.old_state, 1);
IS(LWIP_CORE_LOCK_QUERY_HOLDER, 0); IS(LWIP_CORE_LOCK_MARK_HOLDER, 1); IS(LWIP_CORE_IS_TCPIP_INITIALIZED, 4); IS(sizeof(sys_sem_t), 4);
#ifdef CONFIG_LWIP_TCPIP_CORE_LOCKING
IS(LWIP_TCPIP_CORE_LOCKING, 1);
#else
IS(LWIP_TCPIP_CORE_LOCKING, 0);
#endif
IS(sizeof(((struct dhcp *)0)->tries), 1); AT(struct dhcp, tries, 6); IS(AF_INET, 2); IS(AF_INET6, 10);

IS(sizeof(esp_netif_config_t), 12); AT(esp_netif_config_t, driver, 4); AT(esp_netif_config_t, stack, 8);
AT(esp_netif_inherent_config_t, flags, 0); AT(esp_netif_inherent_config_t, mac, 4); AT(esp_netif_inherent_config_t, ip_info, 12);
AT(esp_netif_inherent_config_t, get_ip_event, 16); AT(esp_netif_inherent_config_t, lost_ip_event, 20); AT(esp_netif_inherent_config_t, if_key, 24);
AT(esp_netif_inherent_config_t, if_desc, 28); AT(esp_netif_inherent_config_t, route_prio, 32);
AT(esp_netif_driver_ifconfig_t, transmit, 4); AT(esp_netif_driver_ifconfig_t, transmit_wrap, 8); AT(esp_netif_driver_ifconfig_t, driver_free_rx_buffer, 12);
AT(struct esp_netif_netstack_config, lwip.init_fn, 0); AT(struct esp_netif_netstack_config, lwip.input_fn, 4);
AT(esp_netif_driver_base_t, post_attach, 0);
IS(ESP_NETIF_DHCP_CLIENT, 1); IS(ESP_NETIF_DHCP_SERVER, 2); IS(ESP_NETIF_FLAG_AUTOUP, 4); IS(ESP_NETIF_FLAG_GARP, 8); IS(ESP_NETIF_FLAG_EVENT_IP_MODIFIED, 16);
IS(ESP_NETIF_FLAG_IS_PPP, 32); IS(ESP_NETIF_FLAG_IS_BRIDGE, 64); IS(ESP_NETIF_FLAG_MLDV6_REPORT, 128);
IS(ESP_NETIF_STARTED, 1); IS(ESP_NETIF_GOT_IP, 2); IS(ESP_NETIF_STOPPED, 3); IS(ESP_NETIF_LOST_IP, 4); IS(ESP_NETIF_SET_DEFAULT, 5);
IS(ESP_NETIF_DHCP_INIT, 0); IS(ESP_NETIF_DHCP_STARTED, 1); IS(ESP_NETIF_DHCP_STOPPED, 2);
IS(sizeof(esp_netif_ip_info_t), 12); AT(esp_netif_ip_info_t, netmask, 4); AT(esp_netif_ip_info_t, gw, 8);
IS(sizeof(ip_event_got_ip_t), 20); AT(ip_event_got_ip_t, ip_info, 4); AT(ip_event_got_ip_t, ip_changed, 16);
IS(sizeof(ip_event_got_ip6_t), 28); AT(ip_event_got_ip6_t, ip6_info, 4); AT(ip_event_got_ip6_t, ip_index, 24);
IS(sizeof(ip_event_ap_staipassigned_t), 16); AT(ip_event_ap_staipassigned_t, ip, 4); AT(ip_event_ap_staipassigned_t, mac, 8);
#ifdef CONFIG_ESP_NETIF_REPORT_DATA_TRAFFIC
IS(sizeof(ip_event_tx_rx_t), 12); AT(ip_event_tx_rx_t, len, 4); AT(ip_event_tx_rx_t, dir, 8); IS(ESP_NETIF_TX, 0); IS(ESP_NETIF_RX, 1);
#endif
IS(IP_EVENT_AP_STAIPASSIGNED, 2); IS(IP_EVENT_GOT_IP6, 3); IS(IP_EVENT_TX_RX, 8); IS(ESP_NETIF_IP_EVENT_GOT_IP, 1); IS(ESP_NETIF_IP_EVENT_LOST_IP, 2);
IS(sizeof(esp_netif_pair_mac_ip_t), 12); AT(esp_netif_pair_mac_ip_t, ip, 8);
IS(ESP_NETIF_OP_SET, 1); IS(ESP_NETIF_OP_GET, 2); IS(ESP_NETIF_DNS_MAIN, 0);
IS(SUBNET_MASK, 1); IS(ESP_NETIF_SUBNET_MASK, 1); IS(DOMAIN_NAME_SERVER, 6); IS(ROUTER_SOLICITATION_ADDRESS, 32); IS(REQUESTED_IP_ADDRESS, 50);
IS(IP_ADDRESS_LEASE_TIME, 51); IS(ESP_NETIF_CAPTIVEPORTAL_URI, 114); IS(ESP_NETIF_IP_REQUEST_RETRY_TIME, 52);
IS(ESP_NETIF_VENDOR_SPECIFIC_INFO, 43); IS(ESP_NETIF_VENDOR_CLASS_IDENTIFIER, 60);
IS(OFFER_ROUTER, 1); IS(OFFER_DNS, 2); IS(DHCPS_LEASE_TIME_DEF, 120); IS(DHCPS_MAX_LEASE, 100);
AT(dhcps_lease_t, enable, 0); AT(dhcps_lease_t, start_ip, 4); AT(dhcps_lease_t, end_ip, 8);
IS(ESP_IP6_ADDR_IS_UNKNOWN, 0); IS(ESP_IP6_ADDR_IS_GLOBAL, 1); IS(ESP_IP6_ADDR_IS_LINK_LOCAL, 2); IS(ESP_IP6_ADDR_IS_SITE_LOCAL, 3);
IS(ESP_IP6_ADDR_IS_UNIQUE_LOCAL, 4); IS(ESP_IP6_ADDR_IS_IPV4_MAPPED_IPV6, 5);
IS(ESP_ERR_ESP_NETIF_INVALID_PARAMS, 0x5001); IS(ESP_ERR_ESP_NETIF_IF_NOT_READY, 0x5002); IS(ESP_ERR_ESP_NETIF_DHCPC_START_FAILED, 0x5003);
IS(ESP_ERR_ESP_NETIF_DHCP_ALREADY_STARTED, 0x5004); IS(ESP_ERR_ESP_NETIF_DHCP_ALREADY_STOPPED, 0x5005); IS(ESP_ERR_ESP_NETIF_DHCP_NOT_STOPPED, 0x5007);
IS(ESP_ERR_ESP_NETIF_DRIVER_ATTACH_FAILED, 0x5008); IS(ESP_ERR_ESP_NETIF_MLD6_FAILED, 0x500B); IS(ESP_ERR_ESP_NETIF_IP6_ADDR_FAILED, 0x500C);
IS(ESP_ERR_ESP_NETIF_DHCPS_START_FAILED, 0x500D); IS(ESP_FAIL, -1); IS(ESP_ERR_NOT_SUPPORTED, 0x106);
