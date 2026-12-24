/* IDF's own lwip_default_hooks.c under other names, for Blood's to be held to. */
#define lwip_hook_ip6_route ref_ip6_route
#define lwip_hook_netconn_external_resolve ref_external_resolve
#define lwip_hook_nd6_get_gw ref_nd6_get_gw
#define lwip_hook_ip6_select_source_address ref_select_source_address
#define lwip_hook_ip6_input ref_ip6_input
#define ip4_netif_exist ref_netif_exist
#define ip4_route_src_hook ref_route_src
#define dhcp_free_vendor_class_identifier ref_free_vendor_class
#define dhcp_get_vendor_specific_information ref_get_vendor_info
#define dhcp_set_vendor_class_identifier ref_set_vendor_class
#define dhcp_parse_extra_opts ref_parse_extra_opts
#define dhcp_append_extra_opts ref_append_extra_opts
#include "lwip_default_hooks.c"
