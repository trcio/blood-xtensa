/* What sha.blood takes from C, checked by the compiler that builds IDF. */
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "hal/sha_types.h"
#include "clock_layout.h"

IS(SHA1, 0); IS(SHA2_256, 1); IS(SHA2_384, 2); IS(SHA2_512, 3); IS(queueQUEUE_TYPE_BINARY_SEMAPHORE, 3); IS(semSEMAPHORE_QUEUE_ITEM_LENGTH, 0);
IS(sizeof(portMUX_TYPE), 8);
