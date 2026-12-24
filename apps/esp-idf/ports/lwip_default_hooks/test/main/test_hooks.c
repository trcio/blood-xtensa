/* Unity cases for the port of lwip_default_hooks.c. Built twice: with every weak hook left to Blood, and with
 * two of them defined by replaced.c. */
#include <stdio.h>
#include <string.h>
#include "sdkconfig.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_netif.h"
#include "lwip/dhcp.h"
#include "lwip/err.h"
#include "lwip/ip6.h"
#include "lwip/ip6_addr.h"
#include "lwip/inet_chksum.h"
#include "lwip/netif.h"
#include "lwip/pbuf.h"
#include "lwip/priv/tcpip_priv.h"
#include "lwip/prot/dhcp.h"
#include "lwip/tcpip.h"
#include "lwip/udp.h"
#include "lwip_default_hooks.h"
#include "unity.h"

#ifndef CONFIG_TEST_REPLACE_HOOKS
#define CONFIG_TEST_REPLACE_HOOKS 0
#endif

extern int g_replaced_input, g_replaced_route;
bool ip4_netif_exist(const ip4_addr_t *src, const ip4_addr_t *dest), ref_netif_exist(const ip4_addr_t *src, const ip4_addr_t *dest);
struct netif *ref_route_src(const ip4_addr_t *src, const ip4_addr_t *dest);
void ref_parse_extra_opts(struct dhcp *dhcp, uint8_t state, uint8_t option, uint8_t len, struct pbuf *p, uint16_t offset);
void ref_append_extra_opts(struct netif *netif, uint8_t state, struct dhcp_msg *msg_out, uint16_t *options_out_len);
int ref_set_vendor_class(uint8_t len, const char *str), ref_get_vendor_info(uint8_t len, char *str);

static struct netif s_net[2];
static struct netif *s_list;
/* Two interfaces of the test's own in place of lwIP's. Its thread only times out here, and holds the same lock. */
static void with_interfaces(void)
{
    LOCK_TCPIP_CORE();
    s_list = netif_list;
    memset(s_net, 0, sizeof(s_net));
    for (int i = 0; i < 2; i++) {
        s_net[i].next = i ? NULL : &s_net[1];
        s_net[i].flags = NETIF_FLAG_UP | NETIF_FLAG_LINK_UP;
        IP_ADDR4(&s_net[i].ip_addr, 192, 168, 4 + i, 1);
        IP_ADDR4(&s_net[i].netmask, 255, 255, 255, 0);
        s_net[i].mtu = 1500;
        s_net[i].hwaddr_len = 6;
        memcpy(s_net[i].hwaddr, "\x24\x0a\xc4\x01\x02\x03", 6);
    }
    netif_list = s_net;
}
static void without_interfaces(void) { netif_list = s_list; UNLOCK_TCPIP_CORE(); }

static void routing_matches_c(void)
{
    with_interfaces();
    uint32_t addresses[] = { 0, PP_HTONL(0xC0A80401), PP_HTONL(0xC0A80501), PP_HTONL(0xC0A80577), PP_HTONL(0xC0A80601), 0xFFFFFFFF };
    int same = 0, found = 0;
    for (int flags = 0; flags < 8; flags++) {
        s_net[1].flags = flags;
        for (int i = 0; i < 6; i++) {
            for (int j = 0; j < 6; j++) {
                ip4_addr_t src = { addresses[i] }, dest = { addresses[j] };
                struct netif *want = ref_route_src(&src, &dest);
                same += want == ip4_route_src_hook(&src, &dest) && ref_netif_exist(&src, &dest) == ip4_netif_exist(&src, &dest);
                found += want != NULL;
            }
        }
    }
    bool null = ip4_route_src_hook(NULL, NULL) == NULL;
    without_interfaces();
    TEST_ASSERT_EQUAL(8 * 36, same);
    TEST_ASSERT_GREATER_THAN(8 * 6 - 1, found);
    TEST_ASSERT(null);
}

static void dhcp_answers_match_c(void)
{
    static const uint8_t options[] = { 26, 43, 12 }, lengths[] = { 0, 1, 2, 3, 64, 80 };
    static uint8_t payload[80];
    for (int i = 0; i < 80; i++) { payload[i] = i * 7 + 2; }
    struct pbuf *p = pbuf_alloc(PBUF_RAW, 80, PBUF_RAM);
    TEST_ASSERT_NOT_NULL(p);
    pbuf_take(p, payload, 80);
    with_interfaces();
    struct dhcp *dhcp = (struct dhcp *)&payload;
    netif_set_client_data(&s_net[1], LWIP_NETIF_CLIENT_DATA_INDEX_DHCP, dhcp);
    int tried = 0, same = 0, lowered = 0;
    for (int state = 0; state <= 13; state++) {
        for (int o = 0; o < 3; o++) {
            for (int l = 0; l < 6; l++) {
                for (int offset = 0; offset < 80; offset += 13) {
                    s_net[1].mtu = 1500;
                    ref_parse_extra_opts(dhcp, state, options[o], lengths[l], p, offset);
                    uint16_t want = s_net[1].mtu;
                    s_net[1].mtu = 1500;
                    dhcp_parse_extra_opts(dhcp, state, options[o], lengths[l], p, offset);
                    tried++;
                    bool ok = want == s_net[1].mtu;
                    lowered += want != 1500;
#if !CONFIG_LWIP_DHCP_DISABLE_VENDOR_CLASS_ID
                    char a[64], b[64];
                    ok = ok && ref_get_vendor_info(200, a) == 0 && dhcp_get_vendor_specific_information(200, b) == 0 && memcmp(a, b, 64) == 0;
#endif
                    same += ok;
                }
            }
        }
    }
    without_interfaces();
    pbuf_free(p);
    TEST_ASSERT_EQUAL(tried, same);
    TEST_ASSERT_GREATER_THAN(0, lowered);
}

static int s_sent;
static bool append_matches(int state, int used)
{
    static struct dhcp_msg a, b;
    memset(&a, 0xEE, sizeof(a));
    memset(&b, 0xEE, sizeof(b));
    uint16_t na = used, nb = used;
    ref_append_extra_opts(&s_net[0], state, &a, &na);
    dhcp_append_extra_opts(&s_net[0], state, &b, &nb);
    s_sent += na != used;
    return na == nb && memcmp(&a, &b, sizeof(a)) == 0;
}
static void dhcp_messages_match_c(void)
{
    static const char *const hosts[] = { NULL, "", "espressif", "a-name-of-forty-one-letters-for-the-host" };
    with_interfaces();
    int tried = 0, same = 0;
    s_sent = 0;
    for (int state = 0; state <= 13; state++) {
        for (int used = 0; used <= DHCP_OPTIONS_LEN; used++) {
            for (int h = 0; h < 4; h++) {
                s_net[0].hostname = hosts[h];
                s_net[0].hwaddr_len = used % 7;
                tried++;
                same += append_matches(state, used);
            }
        }
    }
    int set = 0;
#if !CONFIG_LWIP_DHCP_DISABLE_VENDOR_CLASS_ID
    /* Longer, then the same length, then shorter: the buffer is made again for each new length. */
    static const char *const classes[] = { "", "blood", "gcc 14", "gcc 13", "x" };
    for (int i = 0; i < 5; i++) {
        int n = strlen(classes[i]);
        set += ref_set_vendor_class(n, classes[i]) == dhcp_set_vendor_class_identifier(n, classes[i]);
        for (int used = 0; used <= DHCP_OPTIONS_LEN; used++) { tried++; same += append_matches(DHCP_STATE_SELECTING, used); }
    }
    set += dhcp_set_vendor_class_identifier(3, NULL) == ERR_ARG && dhcp_get_vendor_specific_information(0, NULL) == ERR_ARG;
#else
    set = 6;
#endif
    without_interfaces();
    TEST_ASSERT_EQUAL(tried, same);
    TEST_ASSERT_EQUAL(6, set);
    TEST_ASSERT_GREATER_THAN(1000, s_sent);
}

static void plain_defaults_choose_nothing(void)
{
    ip6_addr_t to;
    ip6_addr_set_allnodes_linklocal(&to);
    ip_addr_t got;
    err_t err;
    TEST_ASSERT_NULL(lwip_hook_ip6_route(NULL, &to));
    TEST_ASSERT_NULL(lwip_hook_nd6_get_gw(NULL, &to));
    TEST_ASSERT_NULL(lwip_hook_ip6_select_source_address(NULL, &to));
    TEST_ASSERT_EQUAL(0, lwip_hook_netconn_external_resolve("host", &got, 0, &err));
    TEST_ASSERT_EQUAL(CONFIG_TEST_REPLACE_HOOKS, g_replaced_route);
}

/* lwIP's own receive path: does a datagram to all nodes reach a socket, on an interface that has no
 * link-local address and then on one that has? */
#define PORT 4321
static int s_arrived;
static SemaphoreHandle_t s_done;
static void arrived(void *arg, struct udp_pcb *pcb, struct pbuf *p, const ip_addr_t *addr, u16_t port) { s_arrived++; pbuf_free(p); }
static void receive(void *with_address)
{
    static struct netif in;
    memset(&in, 0, sizeof(in));
    in.flags = NETIF_FLAG_UP | NETIF_FLAG_LINK_UP;
    in.mtu = in.mtu6 = 1500;
    if (with_address) {
        ip_addr_t own = IPADDR6_INIT_HOST(0xFE800000, 0, 0, 1);
        in.ip6_addr[0] = own;
        in.ip6_addr_state[0] = IP6_ADDR_PREFERRED;
    }
    struct udp_pcb *pcb = udp_new_ip_type(IPADDR_TYPE_V6);
    udp_bind(pcb, IP6_ADDR_ANY, PORT);
    udp_recv(pcb, arrived, NULL);
    struct pbuf *p = pbuf_alloc(PBUF_RAW, 40 + 8 + 4, PBUF_RAM);
    memset(p->payload, 0, p->tot_len);
    struct ip6_hdr *ip = p->payload;
    IP6H_VTCFL_SET(ip, 6, 0, 0);
    IP6H_PLEN_SET(ip, 12);
    IP6H_NEXTH_SET(ip, IP6_NEXTH_UDP);
    IP6H_HOPLIM_SET(ip, 1);
    ip6_addr_t src, dest;
    IP6_ADDR(&src, PP_HTONL(0xFE800000), 0, 0, PP_HTONL(2));
    ip6_addr_set_allnodes_linklocal(&dest);
    ip6_addr_copy_to_packed(ip->src, src);
    ip6_addr_copy_to_packed(ip->dest, dest);
    uint16_t *udp = (uint16_t *)((char *)p->payload + 40);
    udp[0] = udp[1] = PP_HTONS(PORT);
    udp[2] = PP_HTONS(12);
    pbuf_remove_header(p, 40);
    udp[3] = ip6_chksum_pseudo(p, IP6_NEXTH_UDP, 12, &src, &dest);
    pbuf_add_header(p, 40);
    s_arrived = 0;
    ip6_input(p, &in);
    udp_remove(pcb);
    xSemaphoreGive(s_done);
}
static int datagrams(bool with_address)
{
    s_done = xSemaphoreCreateBinary();
    TEST_ASSERT_EQUAL(ERR_OK, tcpip_callback(receive, (void *)(intptr_t)with_address));
    TEST_ASSERT(xSemaphoreTake(s_done, pdMS_TO_TICKS(5000)));
    vSemaphoreDelete(s_done);
    return s_arrived;
}
static void input_hook_in_use(void)
{
    int before = g_replaced_input;
    int without = datagrams(false), with = datagrams(true);
    printf("without a link-local address: %d arrived; with one: %d; C's hook ran %d times\n", without, with, g_replaced_input - before);
    TEST_ASSERT_EQUAL(1, with);
#if CONFIG_TEST_REPLACE_HOOKS
    TEST_ASSERT_EQUAL(1, without);
    TEST_ASSERT_EQUAL(2, g_replaced_input - before);
#else
    TEST_ASSERT_EQUAL(0, without);
    TEST_ASSERT_EQUAL(0, g_replaced_input - before);
#endif
}

void app_main(void)
{
    ESP_ERROR_CHECK(esp_netif_init());
    UNITY_BEGIN();
    RUN_TEST(input_hook_in_use);
    RUN_TEST(plain_defaults_choose_nothing);
    RUN_TEST(routing_matches_c);
    RUN_TEST(dhcp_answers_match_c);
    RUN_TEST(dhcp_messages_match_c);
    UNITY_END();
}
