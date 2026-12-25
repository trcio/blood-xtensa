# Blood on the ESP32, inside ESP-IDF

Blood's `esp32` target builds static archives that link into an ESP-IDF 5.4.2 app next to gcc's code. This directory holds what surrounds the compiler: C files of IDF rewritten in Blood, the CMake file that links them in place of the originals, and the tools that check the result.

| Path | What it is |
|---|---|
| `cmake/blood.cmake` | swaps a component's C file for a Blood object, without editing IDF |
| `idf/` | the module every port shares: memory at C addresses, registers, critical sections, atomics, `assert`, `ESP_LOGE`. Beside it, `kernel.blood` is what the ports of FreeRTOS's own files share: the critical sections `CONFIG_FREERTOS_UNICORE` chooses between, `configASSERT` and the layout of lists |
| `ports/<name>/` | one IDF C file in Blood, with `layout.c` (gcc checks every C offset and constant the Blood spells out), `port.cmake`, `linker.lf` where ldgen needs telling, and `test/` where IDF's own tests don't reach it |
| `features/<name>/` | an app whose Unity cases, compiled by gcc, check one language feature from C's side |
| `runtime/` | an app whose Unity cases test Blood's runtime on FreeRTOS |
| `same/` | one report, printed on arm64, wasm32 and the ESP32, that must come out equal |
| `bench/` | cycles and stack, gcc's C against the ports; `bench/kernel/` has the scheduler's: switches, notifications, ticks |
| `llvm/` | the smallest reproduction of each LLVM defect met |
| `SCOREBOARD.md`, `GAPS.md` | written by `esp-idf scoreboard` and `esp-idf gaps`; don't edit them |
| `LLVM.md` | which LLVM, and what is wrong with it |

## Linking a port

```sh
idf.py -DCMAKE_PROJECT_INCLUDE=$BLOOD/apps/esp-idf/cmake/blood.cmake "-DBLOOD_PORTS=ringbuf;gpio" build
```

`BLOOD_COMPILER`, `BLOOD_ESP_CLANG` (Espressif's clang 22.1.4, with the GNU assembler that comes in its package) and `BLOOD_STD` (a sealed std store) name the tools, as CMake variables or in the environment. The map file shows `libesp_ringbuf.a(ringbuf.blood.o)` where `ringbuf.c.obj` was.

## Building an archive

```sh
BLOOD_CC=<esp-clang>/bin/clang blood build PKG --target esp32 --emit staticlib -o libport.a
```

`xtensa-esp32-elf` and `xtensa-esp-elf`, the names of ESP-IDF's gcc, mean `esp32` too. A static archive is all this target links. A call in it is gcc's long call, which the image's linker makes a 3-byte `call8` where the callee is within 512 KiB: [LLVM.md](LLVM.md#from-llvms-text-to-an-object) says how, and `features/calls/` checks calls in and out of reach.

What C has that Blood's [FFI guide](../../docs/guide/ffi.md) leaves out:

- `std.ffi.volatile_load_u8`/`_u16`/`_u32` and `volatile_store_*`: C's `volatile` access, for device registers.
- `@c_symbol("name")`: a C symbol's address.
- `@c_static("name", init: [w0, "sym", w2])` or `init: [0; n]`: defines a writable C global of 32-bit words and symbol addresses, and answers a `MutPtr`. The name is one object per linked image. An archive defines every one its package declares, called from Blood or not, so an object only C or the linker reads needs nothing but its declaration, and a package of tables alone needs no `@export`.
- `@c_static(.., const: true)`: the same, read-only, and it answers a `Ptr`. It stays in flash as C's `const` does, in `.rodata.<name>`, so ldgen places it like C's. A write faults. C's own definition replaces it, and Blood reads C's words then. ELF and Apple targets have it, 64-bit ones without addresses in `init`. Windows and WebAssembly refuse it.
- `@asm("rsr.prid %0") fn prid() -> u32;` on an extern op: C's `asm volatile` with a `memory` clobber. Operands are registers, numbered from the result, and an immediate goes in the template. ESP32 only; it needs `"@asm"` in `ffi.symbols`.
- `@export("name", weak: true)`: a function C may define again, as `__attribute__((weak))` is. ESP32 only; see below.
- `std.ffi.VaList` as the last parameter of an `@export`: C's `va_list`, or with `@export("name", variadic: true)` the arguments C passes through `...`. `next_u32`, `next_u64`, `next_f64` and `next_ptr` read them and need `std.Unsafe`, because C has no way to say what was passed; `std/ffi/va_list.blood` says how each C type is read. A list can go on to a C function or an `@indirect` call, which gets a copy, so no `va_copy` is needed. It can't be stored or returned. ESP32 only.

## One function for C and Blood

An `@export` that Blood calls too is in the image once: Blood's call goes to the C function, in the section `linker.lf` gave it, and costs a `call` as in C. Small bodies are still taken in line. It needs nothing from the port, and an export that only C calls is the same code as ever.

The two calls have to put every argument in the same place. These exports keep a second copy for Blood, dropped when no Blood code calls it, and in flash unless `linker.lf` places the whole file:

- one with a `bool`, 8-bit or 16-bit parameter: C's caller extends it to the register, Blood's doesn't. A narrow result is fine;
- one with a 64-bit parameter that C starts on an even register, past an unused one: `(u32, u64)`, though not `(u64, u32)`;
- one with a slice, `Option`, handle, enum, C integer of target size, `VaList` or struct by value, or with a `mut` pointer beside another pointer;
- one that opens an arena, has a `requires`, or is `signal_safe`.

A weak export has its own way, below. `features/shared/` calls each kind from both sides.

## Weak exports

`@export("esp_reset_hook", weak: true)` is a default. C's ordinary definition of the name replaces it, from an object the app links or from an archive's object that is linked for another reason; an archive's object is never linked just to replace it, as in C. Two exports of one name in one Blood package are refused, weak or not. Between two Blood objects the linker decides: a strong export wins over a weak one, and of two weak ones the first linked stays.

Blood's own calls get the replacement too, from any file and through a function value. Each is a C call of the symbol, so it costs what C pays: a `call` and the callee's stack frame, where a Blood function would have been taken in line, and the checks a C entry makes of its arguments. The compiler takes nothing from the default's body. That is why a weak export refuses `requires`, `ensures` and a refined result, which C's replacement would not keep.

A caller that runs with the flash cache off needs both in RAM: the default through `linker.lf`, by its C name, and the replacement through `IRAM_ATTR`. A `@cold` one is reached through a small function in between, in `.text.<Blood name>`, which `linker.lf` has to name as well.

`features/weak/` tests every kind of parameter and result. A weak *reference*, `extern __attribute__((weak)) f` compared with `NULL`, has no Blood form yet.

## Data and code in a named section

`section: ".."` on `@c_static` and `@export` is C's `__attribute__((section("..")))`. ESP32 only: every other target refuses it, because a section means what the image's linker script says.

```
@c_static("s_count", init: [0], section: ".rtc.data") fn count() -> std.ffi.MutPtr<u32>;
@c_static("s_kept", init: [0; 4], section: ".rtc_noinit") fn kept() -> std.ffi.MutPtr<u32>;
/// ESP_SYSTEM_INIT_FN(my_init, CORE, BIT(0), 120): the function, then `cores | stage << 16`.
@c_static("esp_system_init_fn_my_init", init: ["my_init", 1], section: ".esp_system_init_fn.120") fn record() -> std.ffi.MutPtr<u32>;
/// __attribute__((constructor))
@c_static("my_ctor_entry", init: ["my_ctor"], section: ".ctors") fn ctor() -> std.ffi.MutPtr<u32>;

@export("wake_stub", section: ".rtc.text") pub fn wake_stub() { .. }
```

- **A record nobody reads is declared like any other static.** The archive defines it, and `blood.cmake` roots every `@export` and `@c_static` when it joins the archive. A build that links the archive itself passes `-u <name>` for each, or links it whole: the linker leaves out an archive member nothing refers to, and says nothing. The component also has to be in the link at all, as with C.
- **The section's flags are gcc's** for the same C object: writable data, 4-aligned. Zeros in `.rtc.data` are bytes in the image.
- **`bss` and `noinit` sections** (any name with a part `bss`, or one ending in `noinit`) take only `init: [0; n]`, since the image holds nothing for them. A `noinit` object is not zero at power-on, whatever `init` says.
- **An `@export` with a section is there whole**: its entry, the body in line, and its literals in the section beside it that gcc would use. What it calls is not: a helper too big to go in line, a string, or a checked `+`, whose trap reports through flash. Use `wrapping_add`, `idf.load` and small helpers in code that runs without flash. `linker.lf` can't move it, as it matches `.text.<name>`.

## Writing a port

- **Pointers are `u32`.** That is their width in C's structs here. Shared memory goes through `idf.load` and `idf.store` inside a critical section, registers through `idf.reg_*`.
- **A `CStr` in a `@repr(C)` struct takes 16 bytes, 8-aligned**, where C's pointer takes 4, and nothing refuses it: give the field a `u32`, as `ports/ets_timer_legacy` does.
- **State is `@c_static`.** Its name is a linker symbol, so give it the port's own.
- **Memory whose size depends on the configuration is defined in `layout.c`** and reached by `@c_symbol`, since `@c_static` takes a literal size. `ports/timers` and `ports/queue` each have one.
- **A C string handed on through a function that isn't inlined is checked for null,** which links the runtime's panic: about 300 bytes of IRAM and 208 of RAM, once per image however many ports have one, and its texts in flash. `@inline(always)` on the function avoids it. So does testing a function pointer before calling it.
- **Every offset and constant copied from C goes into `layout.c`** as a `_Static_assert`. IDF's options change its structs: a constant that depends on one takes it from `sdkconfig`, a namespace the build writes for the options `port.cmake` lists.
- **An offset that depends on another library's options**, as mbedTLS's structs' do on `mbedtls_config.h`, has no constant to assert. `layout.c` defines it as a weak absolute symbol, `__asm__(".weak name\n.set name, %0" :: "i"(offsetof(..)))`, and Blood reads the symbol's address, `Place.name().raw().to_u32()`: one `l32r`, where C has an immediate. `ports/esp_tls/tls_layout.h` and `ports/bignum_alt/mpi_layout.h` do so. An accessor of the library, where it has one, is better still.
- **A component that builds its C files into another library** says so with `TARGET`: mbedTLS's drivers are in `mbedcrypto`, so `ports/esp_aes` has `blood_replace(COMPONENT mbedtls TARGET mbedcrypto ..)`.
- **A function keeps its C name as its section.** An `@export` is in `.text.<C name>` and a helper in `.text.<Blood name>`, so `linker.lf` places Blood as it places C. Small helpers are always inlined. A helper that `linker.lf` names must be `@inline(never)`: LLVM may inline it at one optimization level and not at another, and ldgen refuses a name that isn't there. Where the options may change which is which, a helper that must be in IRAM can have an `@export` of its own and be called by that symbol, as in `ports/esp_timer`.
- **A `const` table is `@c_static(.., const: true)`**, whoever reads it. Fields below 32 bits are packed into words by hand, the first in the low bits: `{uint8_t a; int8_t b; int16_t c;}` holding 7, -3 and -300 is `0xFED4FD07`. A string it points at is a table of its own, named in `init`. `init` can't hold an address with an offset, or one that isn't on a word. `features/const` checks a packed struct against gcc's.
- **C's `DRAM_ATTR` on one constant is a line in `linker.lf`**, `file: NAME (noflash)`, as in `ports/gpio_periph`.
- **Data in instruction RAM is read and written with `idf.word_at` and `idf.set_word_at`**, one `l32i` or `s32i` each. That memory takes only 32-bit accesses, and LLVM turns a plain `idf.load(p) & 255` into a byte load (`llvm/narrow-word.c`). The heap's ports do all their bookkeeping this way. `idf.reg_*` is as safe and slower: `volatile` puts a `memw` before each access.
- **An export another function of the same port calls** is called directly, unless it is one of those that [keep a second copy](#one-function-for-c-and-blood). Call such a one by its C name, through an `extern service`: the copy would be in flash. `ports/queue` binds several.
- **A string literal, not a `const` string, in code that runs with the flash cache off.** A `const` `CStr` is a record in flash, read before the branch that needs it.
- **C's alias attribute is `ALIASES new=export` in `port.cmake`**, a second symbol at the same address, and `WITHOUT export` leaves out what this configuration's C doesn't define.
- **A constructor stays in the object** whether anything names it or not: lld keeps `.ctors`, so `WITHOUT` doesn't take it out. When only some configurations have it, give it a file of its own that `port.cmake` adds with `SHARED`, as `ports/spi_common` does.
- **A weak reference**, `if (hook != NULL) hook()`, is `@asm(".weak hook ; movi %0, hook") fn hook() -> u32;`, 0 when nothing defines it, and an `@indirect` call.
- **Ports of one component that share a private header** share a Blood file the same way: `SHARED <file>` in `port.cmake` builds each with its own copy. The MCPWM driver's eight files have `ports/mcpwm_com/mcpwm.blood` for `mcpwm_private.h`, and each can still be swapped alone.
- **A helper that `linker.lf` names, or that IDF's own names, is `@inline(never)`**: taken in line everywhere, it has no section left and ldgen stops the build. C keeps its `static` functions apart unless they are small, so the same mark on the helpers most exports call made `ports/ledc` 11% smaller.
- **A struct in `...`** is read a word at a time. One that doesn't fit in the registers left is wholly in memory, so pass over those registers first (`ports/mcpwm_gen`). A struct of up to six words by value, as a named argument, is that many `u32` ones.
- **A function that takes a `CStr` checks it**, and so does `c"..".as_ptr()`: that brings in the runtime's trap messages, or its arena, 0.6 to 6 KB. Make the function `@inline(always)`; or export it with `u32` parameters and call it through an `extern service` that says `CStr`, as `ports/task_wdt` does; or name the string with a `const` static. An `@indirect` call checks for a null function too, unless the code around it already has.
- **A `bool` in a struct C fills in is checked when C returns.** Read C's flags as a word, as `Post` in `ports/esp_event` does.
- **Another component's `linker.lf` may name a C file's private functions**, and the build stops when they are gone: `esp_pm` does so to `task_wdt.c` when `CONFIG_PM_SLP_IRAM_OPT` is on. Search every `linker.lf` for the file's name.
- **Each string has a section of its own, `.rodata.str.<hash>`,** so the linker drops the ones no linked function uses and keeps one of each in the image. The runtime's own strings do too. The rest of `.rodata` goes by name as before.
- **An `@indirect` service is provided on its own**, `provide { Callback } { .. }` inside the `provide` of the rest, and only where that one has `std.Unsafe`. A helper that calls through it says `needs { Callback }`.
- **A function C or another task calls by address takes a pointer as `u32`** and reads the struct with `Ptr.read_unchecked()`. A `@repr(C)` parameter of an `@export` is checked for null, with the panic.
- **A local array indexed only by constants doesn't stay an array**: LLVM makes a number of each element and moves them about on the stack, twice the frame and slower (`ports/esp_sha1`'s schedule: 208 bytes against 128). Give the function that works on it an `@export` and call it by its C name with the array's address, `mut words`, as the hashes do.
- **A failed assert that LLVM thinks may return costs stack.** C knows that `__assert_func` doesn't, and an extern can't say so. `idf.check_or_stop` ends in a loop after it, which says it: in `ports/tlsf` that took 16 bytes off every helper's frame and 4 to 159 bytes off its functions. New ports should use it; the older ones still have `idf.check`.
- **An `@asm` op may use the shift register, but can't tell LLVM.** So a function with `ssai` in one must not shift a wide number, nor any by an amount it only knows as it runs. `ssai 27 ; src %0, %1, %1` is a rotation in two instructions where LLVM makes three. An op is also a fence: LLVM moves no load or store past it, so words that are read in front of one are there when they are used, and the chip waits two cycles for a word that is used at once. `ports/esp_sha1` took both to go from twice gcc's time to a little less than it.
- **An `@export` and a `@c_static` with one C name** are not refused, and callers of the one can get the other without a word.
- **The deepest call decides a task's stack**, not the largest frame. Two calls one after the other cost the larger of the two, one inside the other cost both: `ports/esp_bignum` divides before it takes the power, from the same function, as the division goes deepest.
- **State that debuggers look for keeps its C name and type in `layout.c`**, as `ports/tasks` does with `pxCurrentTCBs`, the task lists and `TCB_t`. Variables nobody looks for are better in one `@c_static`: a function reaches them all with one address, where C loads one for each.
- **Past 256 functions or 6000 weighted operations** (`EMIT_FN_RELEASE_SINGLE_MAX_WOPS`) a package is compiled as several LLVM modules, and `@inline(always)` ends at a module's edge: helpers come out of line with their null checks and the panic, in flash if the linker puts them there. `ports/tasks` is just under. `nm <port>.blood.o | grep check` prints nothing while all is well.
- **Code that runs with the flash cache off** may call only IRAM functions and read only RAM: no string constants, no checks that log.
- **A static that another's `init` names can't also be used from Blood** in a second export: the compiler stops with `conflicting shard record`. Leave the address out of `init` and store it at run time, as `ports/esp_flash_spi_init` does.
- **A call through a C struct of function pointers** asks for null first, as `run` in `ports/esp_flash_api` does. That keeps the runtime's panic out of the image, and with it any trap while the flash cache is off. The helpers that make such calls say `needs { Call }`, and each export provides that service in a block of its own.
- **A message printed with the flash cache off, or a function only one configuration has,** can go into `WITHOUT` for the others, statics too, with an `if` around its line in `linker.lf`: `ports/esp_flash_api`.
- **To test a driver's error paths, make up what is under it.** `ports/esp_flash_api/test` has a flash chip that isn't there and lets each call fail in turn, and `ports/esp_ota_ops/test` puts faults in with the linker's `--wrap`. gcc's build of IDF's C says what is right.
- **A DPORT register is read with `idf.dport_read`** where C uses a `DPORT_*` macro, and set, cleared and written with `idf.dport_set`, `dport_clear` and `dport_field`: on chips before v3.0 IDF reads those through a function that works around erratum CPU-3.10. Some macros hide more: `Cache_Read_Disable` holds the other core around the ROM's own.
- **A tag as a `const`** is a record that is read and checked for null, which brings in the panic. Code without the scheduler or the cache writes the tag out in each message, and a refusal in line (`@inline(always)` around `idf.Log.check`), as gcc has it: `ports/esp_mmu_map` is smaller than gcc's that way.
- **When C also has a weak stand-in for an export, in the same component,** `port.cmake` asks for the port's object by a name only it has, with `-u`. ld takes whichever of the two the archive offers first, and the ports' objects are in front of the C ones. `ports/reset_reason` has `panic.c`'s against it, and without that line an app lost why it was reset.
- **Compare the two objects before the images.** `nm -u` of gcc's object and of the port's shows a call that is missing or one too many, which no test may notice: a wrapper in a header, a workaround, the panic.

## What it costs a task

A Blood file that allocates, opens an arena or takes a closure brings the runtime's thread-locals, 332 bytes in `runtime/`, and FreeRTOS carves them out of every task's stack, the 1 KiB ones too. Raise `CONFIG_ESP_IPC_TASK_STACK_SIZE` for such code. No port uses any of it, so they cost nothing per task.

## Chip errata

The test board is an ESP32-D0WD-V3, revision v3.1. Of the 33 entries in [Espressif's errata](https://docs.espressif.com/projects/esp-chip-errata/en/latest/esp32/), 24 list v3.1. These are the ones a port or the compiler has to respect:

| Erratum | What it asks for | Where it is met |
|---|---|---|
| CPU-3.16, CPU-3.18 | `memw` before each access to a peripheral's DPORT address; six or seven `nop`s between two FIFO reads | LLVM puts `memw` before every `volatile` access, so `std.ffi.volatile_*` has it. `ports/i2c_master` and both slaves read the FIFO through IDF's `esp_dport_access_reg_read`, and `ports/uart` leaves reading to IDF's `uart_hal_iram.c`, as C does |
| CPU-3.21 | interrupts off while reading a UART or I2S FIFO | nowhere: IDF's `uart_hal_iram.c`, which `ports/uart` calls as C does, reads in the UART's interrupt and leaves higher ones on. No port reads an I2S FIFO |
| UART-3.17 | work out the FIFO's length from its two offsets, not `fifo_cnt` | `ports/uart` |
| GPIO-3.6 | set the pulls of RTC pads through the RTC registers | `ports/gpio`, as IDF's C does |
| GPIO-3.14 | no edge interrupt alongside another interrupt in the same group of pins | the caller's to respect, as with IDF's C |
| WDT-3.15 | a level 4 or 5 interrupt that breaks a cache live lock | IDF's `.S` files, which stay as they are |

CPU-3.9, CPU-3.10 and RES-3.8 are fixed in v3.0. The others that list v3.1 concern CAN, the ULP coprocessor, LEDC fades, the PHY clock, RTC reads after light sleep and GPIO36/39.

## Licence

The ports are rewrites of Espressif's C, so `ports/` is under ESP-IDF's Apache License 2.0 (`ports/LICENSE`), and each file names the C it came from. The ports of FreeRTOS's own files (`list`, `event_groups`, `stream_buffer`, `timers`, `queue`, `tasks`, `port`) and `idf/kernel.blood` are under FreeRTOS's MIT licence instead (`ports/LICENSE-FREERTOS`), which each of them carries. Everything else here is under Blood's MIT licence.
