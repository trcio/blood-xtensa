# Which LLVM, and what is wrong with it

Blood's `esp32` target uses Espressif's esp-clang 22.1.4.

| | Espressif 18.1.2, which IDF 5.4.2 pins | Espressif 22.1.4 | upstream 22.1.8, Xtensa enabled as experimental |
|---|---|---|---|
| reads the IR Blood writes | no: `getelementptr nuw` is newer than it | yes | yes, but its backend gives up on 9 of the 31 modules of a small program ("fixup value must be 4-byte aligned", and the scavenger failure below) |
| builds IDF's own apps | the one tried, `esp_ringbuf` | 177 of 202, with the adjustments below | no: its clang refuses `-mcpu=esp32` |
| `bitcast <16 x i1>` to an integer | crashes | wrong code | gives up: "Cannot select" |

## Defects in Espressif's backend, and what Blood does about each

`llvm/` holds the file named; both of Espressif's releases have the defect unless the table says otherwise. Upstream has the first four too, though it stops on the first instead of writing wrong code.

| Reproduction | What happens | Blood's answer |
|---|---|---|
| `mask.ll` | `bitcast <16 x i1> %m to i16` stores 16 whole bytes and loads two of them: wrong code with no diagnostic. 18.1.2 crashes. Blood's `Map` looped for ever on it. | builds vector masks lane by lane |
| `difference.ll` | A difference between symbols in two sections loses its subtraction and becomes an absolute address, with no diagnostic. The Xtensa ELF ABI has no such relocation, and gcc's assembler refuses it. | keeps absolute addresses |
| `private.ll` | A `private` function is defined as `.Lname` and called as `name`, which nothing defines. | emits `internal` |
| `scavenge.c` | "Cannot scavenge register without an emergency spill slot" with a frame pointer, when every argument register is live at a call that also passes arguments on the stack. | keeps no frame pointer |
| `tls.c` | 22.1.4 only: an undefined thread-local has no TLS type, and GNU ld refuses the object that defines it. | has GNU's assembler make the object, which types it |
| `small-struct.c` | The front end returns a struct of 1 to 4 bytes through a hidden pointer. gcc returns it in `a2`. | follows gcc |
| `narrow-return.c` | 22.1.4 only: `signed char` results are sign-extended. gcc zero-extends them, and its callers extend again. | follows gcc |
| `narrow-word.c` | A read or write of a whole word becomes a byte access when only some of its bits matter (18.1.2: writes only). C allows it, but the ESP32 faults on a byte access to instruction RAM, where IDF keeps heap headers and interrupt lists it reads as plain words. IDF does it in `tlsf_block_functions.h:103` and `rtc_module.c:147`. gcc narrows some reads at `-O2` as well, never those. QEMU doesn't fault, so only the chip shows it. | an access through `@asm` keeps the word: a port uses `idf.word_at` for anything in instruction RAM |
| `long-call.c` | Every direct call is long, and without the mark that lets GNU ld shorten it: 10 bytes where gcc's calls take 3. | asks LLVM for `call8` and has GNU's assembler write gcc's marked long call ([below](#from-llvms-text-to-an-object)) |
| `literal-text.ll` | `clang -S` prints a function's words before its section, and a name in `.literal` without the quotes it needs. An object assembled from that text has words in flash for code in instruction RAM, or the wrong address. | corrects both in the text |
| `leading-zeros.c` | 22.1.4 only: `__builtin_clz` becomes 40 instructions of shifts and masks. The ESP32 has one for it, `nsau`, which 18.1.2 uses. Right, but slow, and TLSF does it for every `malloc` and `free`. | `idf.leading_zeros` is `nsau`, through `@asm`; `leading_zeros()` itself is still the long way |

`complex-atomic.c` is clang's own, on every target, and Blood never goes through it: `+=` on an `_Atomic` complex number is a load, then a store.

`va_start` is right: `abi_calls.blood` has gcc read lists LLVM starts, and Blood read lists gcc starts, and no argument differs. The two compilers' lists aren't word for word equal once the named parameters pass 16 bytes of stack. LLVM counts from another base, which every reader adds back.

Float division calls a library function: 115 cycles against the 58 of gcc's inline sequence, in IDF's own benchmark. Blood's `f32` division costs the same.

## From LLVM's text to an object

An ESP32 object is made in two steps: clang writes assembly, and `xtensa-esp32-elf-clang-as`, the GNU assembler in the same esp-clang package, assembles it with `--longcalls` (`compiler/emit/cc/esp_asm.blood`). Every direct call is then what gcc's is: a long call that GNU ld makes a `call8` where the callee is within 512 KiB, removing the address word too, and leaves long where it isn't. LLVM's assembler can't do it: the mark is missing, other instructions stand between the load and the call, which ld doesn't accept, and there are no property tables (`.xt.prop`), which ld needs to take bytes out.

- **The instructions are LLVM's.** The text differs from what `clang -S` printed in where the words stand, in quotes, and in the `.cfi_*` lines, which GNU's assembler refuses here. gcc has the same assembler align branch targets, so it may turn a 2-byte instruction into its 3-byte form; ld turns most of them back.
- **`blood build --emit ir` is as before,** with long calls whichever assembler reads it.
- **What stays long:** calls out of reach, calls through a pointer, and calls to ROM functions (`memcpy`, `memset`, `__udivdi3`), which are absolute addresses to ld. gcc's stay long in the same places. ld is careful between two output sections, so a call from instruction RAM to flash that would just reach may stay long, again as gcc's does.
- **With `--symbols`,** an instruction LLVM gives "line 0" shows the line before it, as in gcc's code. Every other line and every variable is where it was.
- **C sources in a package** (`c_sources`) are still assembled by clang: their calls stay long, and GNU ld refuses one that uses a thread-local another object defines (`tls.c`).

## Building IDF 5.4.2 itself with 22.1.4

None of these is a wrong result; each is IDF expecting clang 18 or gcc.

- Constructors go to `.init_array`, which IDF's linker script doesn't collect for the ESP32. Unity's test cases register through constructors, so without `-Xclang -fno-use-init-array` every test app passes with no tests in it.
- New warnings meet IDF's `-Werror=...`.
- `-fdump-rtl-expand` is a gcc option, set by some test configurations.
- The `-Os` bootloader is 192 bytes over its 28 KiB with frame pointers, and larger configurations are over without them.

The 25 of 202 app builds that still fail:

| Why | Builds | Whose fault |
|---|---|---|
| code too big for IRAM, by 2 to 37 KB: LLVM inlines and unrolls more than gcc (`tlsf.c` takes 34 KB against 15) | 7 | LLVM |
| bootloader too big | 4 | LLVM |
| `__ubsan_handle_function_type_mismatch` is missing from IDF's sanitizer runtime | 9 | IDF |
| nested functions (`esp_pm`) and the literal `23.5d` (`cxx/exception`), which only gcc accepts | 5 | IDF's tests |

## IDF's tests on the board, built with 22.1.4

No Blood is involved. In the apps that build, 2,559 cases pass with gcc and 2,333 of those with clang. The other 226, one cause each:

| Cases | Why | Whose fault |
|---|---|---|
| 104 | Byte reads of words in instruction RAM (`narrow-word.c`). Seven cache-off configurations and `mspi_test` stop in `tlsf_block_functions.h:103` before any test runs; one ULP case stops in `rtc_module.c:147`. | LLVM narrows what gcc doesn't; IDF counts on it without `volatile` |
| 40 | The case only passes in gcc's order. clang registers a file's cases last to first. Run back to front, clang passes all of these, and gcc's own build fails the same cases or their neighbours. | IDF's tests |
| 24 | `+=` on `_Atomic` complex numbers loses updates (`complex-atomic.c`) | clang |
| 23 | `ledc`'s cache-off configuration: the code leaves 212 bytes of IRAM, and the heap reports the scrap through `printf` before `printf` works | LLVM's code size |
| 16 | The test panics by writing to address 0. That is undefined in C, so clang drops the write and runs on into the next function. | IDF's test |
| 8 | `protocomm` overflows the main task's stack | LLVM's stack use |
| 6 | `malloc(0) == NULL` is decided by the compiler, which may assume a result it chooses | clang, within the C standard |
| 3 | the division benchmark above | LLVM |
| 2 | `gdbstub_runtime`: GDB's 3-second timeout, which gcc's build also misses | the rig |

What this says about Blood's code: the first row is the one to design for, and the heap's ports read and write every word of a heap whole.
