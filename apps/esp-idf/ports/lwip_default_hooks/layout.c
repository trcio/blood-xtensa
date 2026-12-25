/* The C types lwip_default_hooks.blood addresses by offset, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "sdkconfig.h"
#include "lwip/netif.h"
#include "lwip/err.h"
#include "lwip/dhcp.h"
#include "lwip/prot/dhcp.h"
#include "lwip/prot/iana.h"

#ifndef CONFIG_LWIP_NETIF_STATUS_CALLBACK
#define CONFIG_LWIP_NETIF_STATUS_CALLBACK 0
#endif
#define N CONFIG_LWIP_IPV6_NUM_ADDRESSES
#define CLIENT_DATA (((76 + N * 25 + 3) & ~3) + 8 * N + 20 + 4 * CONFIG_LWIP_NETIF_STATUS_CALLBACK)
#ifdef CONFIG_LWIP_AUTOIP
#define AUTOIP 1
#else
#define AUTOIP 0
#endif
#if defined(CONFIG_LWIP_AUTOIP) || defined(CONFIG_LWIP_DHCP_DOES_ARP_CHECK) || defined(CONFIG_LWIP_DHCP_DOES_ACD_CHECK)
#define ACD 1
#else
#define ACD 0
#endif
#if defined(CONFIG_LWIP_PPP_SUPPORT) || defined(CONFIG_ESP_NETIF_BRIDGE_EN)
#define ESP_NETIF_DATA 1
#else
#define ESP_NETIF_DATA 0
#endif
#define HOSTNAME (CLIENT_DATA + 4 * (3 + AUTOIP + ACD + ESP_NETIF_DATA + CONFIG_LWIP_NUM_NETIF_CLIENT_DATA))

_Static_assert(offsetof(struct netif, next) == 0 && sizeof(ip_addr_t) == 24 && offsetof(ip_addr_t, u_addr) == 0, "next and ip_addr_t");
_Static_assert(offsetof(struct netif, ip_addr) == 4 && offsetof(struct netif, netmask) == 28 && offsetof(struct netif, ip6_addr) == 76, "addresses");
_Static_assert(offsetof(struct netif, client_data) == CLIENT_DATA && LWIP_NETIF_CLIENT_DATA_INDEX_DHCP == 0, "client_data");
_Static_assert(offsetof(struct netif, hostname) == HOSTNAME && offsetof(struct netif, mtu) == HOSTNAME + 4 && sizeof(((struct netif *)0)->mtu) == 2, "hostname and mtu");
_Static_assert(offsetof(struct netif, hwaddr) == HOSTNAME + 8 && offsetof(struct netif, hwaddr_len) == HOSTNAME + 14, "hwaddr");
_Static_assert(offsetof(struct netif, flags) == HOSTNAME + 15 && (NETIF_FLAG_UP | NETIF_FLAG_LINK_UP) == 5, "flags");
_Static_assert(offsetof(struct dhcp_msg, options) == 240 && DHCP_OPTIONS_LEN == CONFIG_LWIP_DHCP_OPTIONS_LEN, "dhcp_msg");
_Static_assert(DHCP_OPTION_MTU == 26 && DHCP_OPTION_CLIENT_ID == 61 && LWIP_IANA_HWTYPE_ETHERNET == 1, "DHCP options");
_Static_assert(DHCP_STATE_OFF == 0 && DHCP_STATE_REQUESTING == 1 && DHCP_STATE_REBOOTING == 3 && DHCP_STATE_REBINDING == 4, "DHCP states");
_Static_assert(DHCP_STATE_RENEWING == 5 && DHCP_STATE_SELECTING == 6 && DHCP_STATE_BACKING_OFF == 12, "DHCP states");
_Static_assert(ERR_OK == 0 && ERR_MEM == -1 && ERR_ARG == -16 && sizeof(mem_size_t) == 4, "lwIP errors");
_Static_assert(LWIP_IPV4 && LWIP_IPV6 && LWIP_NETIF_HOSTNAME && ESP_IP4_ROUTE && !LWIP_SINGLE_NETIF, "IDF's lwIP options");
