# Blood on the ESP32, inside ESP-IDF

Blood's `esp32` target builds static archives that link into an ESP-IDF 5.4.2 app next to gcc's code. This directory holds what surrounds the compiler: C files of IDF rewritten in Blood, the CMake file that links them in place of the originals, and the tools that check the result.

| Path | What it is |
|---|---|
| `cmake/blood.cmake` | swaps a component's C file for a Blood object, without editing IDF |
| `idf/` | the module every port shares: memory at C addresses, registers, critical sections, atomics, `assert`, `ESP_LOGE` |
| `ports/<name>/` | one IDF C file in Blood, with `layout.c` (gcc checks every C offset and constant the Blood spells out), `port.cmake`, and `linker.lf` where ldgen needs telling |
| `runtime/` | an app whose Unity cases test Blood's runtime on FreeRTOS |
| `same/` | one report, printed on arm64, wasm32 and the ESP32, that must come out equal |
| `bench/` | cycles and stack, gcc's C against the ports |
| `llvm/` | the smallest reproduction of each LLVM defect met |
| `SCOREBOARD.md`, `GAPS.md` | written by `esp-idf scoreboard` and `esp-idf gaps`; don't edit them |
| `LLVM.md` | which LLVM, and what is wrong with it |

## Linking a port

```sh
idf.py -DCMAKE_PROJECT_INCLUDE=$BLOOD/apps/esp-idf/cmake/blood.cmake "-DBLOOD_PORTS=ringbuf;gpio" build
```

`BLOOD_COMPILER`, `BLOOD_ESP_CLANG` (Espressif's clang 22.1.4, with its lld) and `BLOOD_STD` (a sealed std store) name the tools, as CMake variables or in the environment. The map file shows `libesp_ringbuf.a(ringbuf.blood.o)` where `ringbuf.c.obj` was.

## Writing a port

- **Pointers are `u32`.** That is their width in C's structs here. Shared memory goes through `idf.load` and `idf.store` inside a critical section, registers through `idf.reg_*`.
- **State is `@c_static`.** Its name is a linker symbol, so give it the port's own.
- **Every offset and constant copied from C goes into `layout.c`** as a `_Static_assert`. IDF's options change its structs: a constant that depends on one takes it from `sdkconfig`, a namespace the build writes for the options `port.cmake` lists.
- **A function keeps its C name as its section.** An `@export` is in `.text.<C name>` and a helper in `.text.<Blood name>`, so `linker.lf` places Blood as it places C. Small helpers are always inlined.
- **Data in instruction RAM is read and written with `idf.reg_*`.** That memory takes only 32-bit accesses, and LLVM turns a plain `idf.load(p) & 255` into a byte load (`llvm/narrow-word.c`). None of the four ports keeps data there; the heap would.
- **Code that runs with the flash cache off** may call only IRAM functions and read only RAM: no string constants, no checks that log.

## What it costs a task

A Blood file that allocates, opens an arena or takes a closure brings the runtime's thread-locals, 332 bytes in `runtime/`, and FreeRTOS carves them out of every task's stack, the 1 KiB ones too. Raise `CONFIG_ESP_IPC_TASK_STACK_SIZE` for such code. The four ports use none of it and cost nothing per task.

## Chip errata

The test board is an ESP32-D0WD-V3, revision v3.1. Of the 33 entries in [Espressif's errata](https://docs.espressif.com/projects/esp-chip-errata/en/latest/esp32/), 24 list v3.1. These are the ones a port or the compiler has to respect:

| Erratum | What it asks for | Where it is met |
|---|---|---|
| CPU-3.16, CPU-3.18 | `memw` before each access to a peripheral's DPORT address; six or seven `nop`s between two FIFO reads | LLVM puts `memw` before every `volatile` access, so `std.ffi.volatile_*` has it. No port reads a FIFO yet |
| CPU-3.21 | interrupts off while reading a UART or I2S FIFO | no port reads one yet |
| UART-3.17 | work out the FIFO's length from its two offsets, not `fifo_cnt` | no port reads it yet |
| GPIO-3.6 | set the pulls of RTC pads through the RTC registers | `ports/gpio`, as IDF's C does |
| GPIO-3.14 | no edge interrupt alongside another interrupt in the same group of pins | the caller's to respect, as with IDF's C |
| WDT-3.15 | a level 4 or 5 interrupt that breaks a cache live lock | IDF's `.S` files, which stay as they are |

CPU-3.9, CPU-3.10 and RES-3.8 are fixed in v3.0. The others that list v3.1 concern CAN, the ULP coprocessor, LEDC fades, the PHY clock, RTC reads after light sleep and GPIO36/39.

## Licence

The ports are rewrites of Espressif's C, so `ports/` is under ESP-IDF's Apache License 2.0 (`ports/LICENSE`), and each file names the C it came from. Everything else here is under Blood's MIT licence.
