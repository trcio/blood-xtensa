#include <sys/time.h>
#include "support.h"
#include "esp_event.h"
#include "esp_netif.h"

void app_main(void)
{
    struct timeval now = { .tv_sec = 1780315200 }; /* 2026-06-01 */
    settimeofday(&now, NULL);
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    server_start();
    test_transport();
    test_ws();
    test_tls();
    printf("all cases done\n");
}
