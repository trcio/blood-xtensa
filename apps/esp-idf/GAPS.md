<!-- Written by `esp-idf gaps` from clang's IR and AST of IDF's own C. Don't edit it: change gaps.blood and run it again. -->
# What ESP-IDF 5.4.2's C uses, and what Blood has for it

Counted over the 645 C files IDF builds for the ESP32 in its test apps. A header's inline function counts in each file that uses it. Examples are under `components/`.

| C uses | Files | Uses | For example | In Blood |
|---|---|---|---|---|
| header inline functions and macros (397 functions two files or more share) | 157 | 946 | `hal/esp32/include/hal/gpio_ll.h:270` | **By hand.** There is no symbol to link against, so a port writes the operation out in Blood. A `layout.c` compiled by gcc holds it to the header's offsets and constants. |
| volatile load | 172 | 5417 | `hal/esp32/include/hal/gpio_ll.h:547` | **New:** `std.ffi.volatile_load_u8`, `_u16`, `_u32`. |
| volatile store | 184 | 4921 | `hal/esp32/include/hal/gpio_ll.h:272` | **New:** `std.ffi.volatile_store_u8`, `_u16`, `_u32`. |
| bitfield member access | 230 | 15999 | `hal/esp32/include/hal/gpio_ll.h:272` | **By hand**, with masks: a bitfield write is a read, a masked change and a write. Blood has no C bitfields, and none of the four ports needed them. |
| function in IRAM (IRAM_ATTR) | 109 | 511 | `esp_driver_gpio/src/gpio.c:477` | **Works** through ldgen: each function has a `.text.<name>` section, and the port's `linker.lf` names it. |
| data forced to DRAM (DRAM_ATTR, DRAM_STR) | 35 | 89 | `spi_flash/esp_flash_api.c:32` | **Works** for writable data, which is in RAM already, and for a whole file's constants through ldgen. One constant alone takes `section: ".dram1"` on its `@c_static`. |
| RTC memory (RTC_*_ATTR) | 3 | 7 | `esp_hw_support/sleep_modes.c:293` | **New:** `section: ".rtc.data"` on `@c_static`, `section: ".rtc.text"` on `@export`. |
| linker-collected record (ESP_SYSTEM_INIT_FN and kin) | 13 | 21 | `esp_timer/src/esp_timer_init.c:27` | **New:** the same `section:` argument, on a static that holds the function's address. `ports/esp_timer_init` has one. |
| other named section | 2 | 13 | `bootloader_support/src/bootloader_common_loader.c:254` | **New:** the same `section:` argument. |
| inline assembly | 72 | 493 | `esp_hw_support/include/esp_fault.h:44` | **New:** `@asm("rsr.prid %0")` on an extern op, with at most one result, register operands only. It can't move the stack pointer, which FreeRTOS's port and the panic handler do. |
| variadic function defined | 16 | 31 | `log/src/os/log_write.c:38` | **New:** `@export("name", variadic: true)` whose last parameter is `mut args: std.ffi.VaList`, read with `next_u32`, `next_u64`, `next_f64` and `next_ptr`, or passed on to C. Without `variadic` it is C's `va_list`. A struct passed through `...` can't be read. |
| variadic function called | 292 | 4562 | `esp_driver_gpio/src/gpio.c:404` | **Works.** One extern op per combination of argument types. |
| weak function | 14 | 17 | `esp_system/panic.c:493` | **New:** `@export("name", weak: true)`, which Blood's own calls go through as well. A weak reference, `extern` and tested against `NULL`, is still missing. |
| weak data | 6 | 20 | `esp_app_format/esp_app_desc.c:26` | **New:** every `@c_static` is a weak definition. IDF's weak constants also need `section:`. |
| mutable static, zero | 195 | 488 | `esp_timer/src/esp_timer.c:88` | **New:** `@c_static("s_ctx", init: [0; 16])`, which is one linker symbol: two ports must not reuse a name. |
| mutable static, initialized | 285 | 526 | `esp_driver_uart/src/uart.c:207` | **New:** `@c_static`, with words and symbol addresses in `init`. |
| mutable data exported to C | 54 | 193 | `esp_wifi/esp32/esp_adapter.c:623` | **New:** `@c_static`, under the name C exports. |
| constant data exported to C | 80 | 157 | `soc/esp32/gpio_periph.c:10` | **New:** `@c_static(.., const: true)`, in flash. Fields below 32 bits are packed into words by hand, and a string it points at is a table of its own. Two can't be written: one holds an address plus an offset, one an address off a word. |
| interrupt handler registered | 38 | 46 | `esp_driver_uart/src/uart.c:1880` | **Works.** An `@export` is an ordinary C function, so its address goes to `esp_intr_alloc`. |
| atomic operation | 12 | 161 | `esp_driver_gptimer/src/gptimer.c:346` | **Works** on Blood's own `Atomic<T>`. For a word in a C struct a port uses `@asm`, because `std.rt`'s raw atomics are closed to packages. |
| alloca or VLA | 6 | 11 | `heap/heap_caps_init.c:68` | **By hand**, with a fixed bound or the heap. Blood has no stack allocation of a size known only at run time. |
| goto | 339 | 1711 | `esp_ringbuf/ringbuf.c:795` | **Works** without it: early returns and loops. |
| setjmp or longjmp | 2 | 3 | `esp_system/port/arch/xtensa/expression_with_stack.c:59` | **Missing**, and best left in C: one file switches stacks with it, the other is a vendored regex. |
| flexible array member | 9 | 18 | `bt/common/osi/buffer.c:27` | **Works** through a pointer and an offset. |
| packed record | 109 | 611 | `esp_wifi/include/esp_mesh.h:286` | **Works** through a pointer and an offset. `@repr(C)` has no packed form. |
| constructor function | 17 | 17 | `driver/i2c/i2c.c:1730` | **New:** the same `section:` argument, on a static in `.ctors` that holds the function's address. |

No file uses: no-init data, thread-local, computed goto, naked function.
