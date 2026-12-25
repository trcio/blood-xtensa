/* What esp_netif_objects.blood takes from C, checked by the compiler that builds IDF. */
#include "esp_netif.h"
#include "esp_netif_private.h"
_Static_assert(sizeof(esp_event_base_t) == 4 && sizeof(size_t) == 4, "IP_EVENT and the count are words");
_Static_assert(ESP_ERR_NO_MEM == 0x101 && ESP_ERR_NOT_FOUND == 0x105, "errors");
