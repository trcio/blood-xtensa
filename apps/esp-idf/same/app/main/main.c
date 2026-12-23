/* Prints what the `same` package computes, between two marks run-same looks for. */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

void same_report(void);
void same_emit(const char *text, size_t n) { fwrite(text, 1, n, stdout); }

void app_main(void)
{
    printf("SAME-BEGIN\n");
    same_report();
    printf("SAME-END\n");
    printf("stack: %u of 32768 bytes never used\n", (unsigned)uxTaskGetStackHighWaterMark(NULL));
}
