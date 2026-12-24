/* What an application that wants its own hooks writes: ordinary definitions. */
#include "sdkconfig.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"

int g_replaced_input, g_replaced_route;
#if CONFIG_TEST_REPLACE_HOOKS
int lwip_hook_ip6_input(struct pbuf *p, struct netif *inp) { g_replaced_input++; return 0; }
struct netif *lwip_hook_ip6_route(const ip6_addr_t *src, const ip6_addr_t *dest) { g_replaced_route++; return NULL; }
#endif
