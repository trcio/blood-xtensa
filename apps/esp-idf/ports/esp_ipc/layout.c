/* The constants esp_ipc.blood spells out, checked by the compiler that builds IDF, and the memory of its semaphores, whose
   size depends on FreeRTOS's options. */
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "esp_attr.h"
#include "esp_err.h"

DRAM_ATTR StaticSemaphore_t blood_ipc_mutexes[CONFIG_FREERTOS_NUMBER_OF_CORES];
DRAM_ATTR StaticSemaphore_t blood_ipc_answers[CONFIG_FREERTOS_NUMBER_OF_CORES];
const uint32_t blood_ipc_semaphore_bytes = sizeof(StaticSemaphore_t);

_Static_assert(CONFIG_FREERTOS_NUMBER_OF_CORES <= 2 && portNUM_PROCESSORS == CONFIG_FREERTOS_NUMBER_OF_CORES, "cores");
_Static_assert(configMAX_PRIORITIES - 1 == 24 && taskSCHEDULER_RUNNING == 2 && eIncrement == 2 && tskDEFAULT_INDEX_TO_NOTIFY == 0, "tasks");
_Static_assert(queueQUEUE_TYPE_MUTEX == 1 && queueQUEUE_TYPE_BINARY_SEMAPHORE == 3 && semSEMAPHORE_QUEUE_ITEM_LENGTH == 0, "semaphores");
_Static_assert(ESP_FAIL == -1 && ESP_ERR_INVALID_ARG == 0x102 && ESP_ERR_INVALID_STATE == 0x103 && pdTRUE == 1 && portMAX_DELAY == 0xffffffff, "results");
