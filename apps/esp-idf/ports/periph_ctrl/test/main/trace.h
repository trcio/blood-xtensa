// A trace of what a case sees, and its checksum against gcc's. The log's lines and the ROM's go into it too.
#pragma once
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>

void begin(void);
void note(const char *format, ...) __attribute__((format(printf, 1, 2)));
void finish(const char *name, uint32_t want);

// Runs a call that may abort or fail an assertion, which goes into the trace instead.
extern jmp_buf way_out;
extern volatile bool catching;
#define CATCH(call) do { \
        catching = true; \
        if (!setjmp(way_out)) { \
            call; \
            note("came back"); \
        } \
        catching = false; \
    } while (0)
// For the end of something that doesn't come back.
void get_out(const char *how) __attribute__((noreturn));

// Has every line go through `change` before it is written down.
extern void (*change_line)(char *line, unsigned room);
