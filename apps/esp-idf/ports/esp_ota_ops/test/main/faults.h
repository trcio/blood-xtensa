/* The functions under the code being tested, as the tests see them: what was called, and which call is to fail. */
#pragma once
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"

typedef struct {
    int count;              // calls since faults_clear()
    int fail_at;            // the call that fails, from 1; 0 for none
    int fail_for;           // how many calls in a row fail from there
    esp_err_t error;        // with what
    struct { uint32_t at, size; } calls[32];
} fault_t;

extern fault_t f_erase, f_write, f_write_encrypted, f_map, f_verify;
extern int f_torn;                  // a failing write still writes this many bytes
extern bool f_encryption;           // what esp_flash_encryption_enabled() answers
extern bool f_verify_real;          // whether esp_image_verify() looks at the image
extern uint32_t f_running_at;       // what spi_flash_cache2phys() answers, 0 for the truth
extern const uint8_t *f_table;      // what the partition table's page is mapped to, NULL for flash
extern uint32_t f_secure_version;   // the version in the "eFuses", and the last one burnt
extern int f_burnt;
extern jmp_buf f_restart;           // where esp_restart() goes
extern bool f_restart_armed;

void faults_clear(void);
