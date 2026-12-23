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
| `tls.c` | 22.1.4 only: an undefined thread-local has no TLS type, and GNU ld refuses the object that defines it. | joins the archive into one object with lld, which doesn't mind |
| `small-struct.c` | The front end returns a struct of 1 to 4 bytes through a hidden pointer. gcc returns it in `a2`. | follows gcc |
| `narrow-return.c` | 22.1.4 only: `signed char` results are sign-extended. gcc zero-extends them, and its callers extend again. | follows gcc |
| `narrow-word.c` | A read or write of a whole word becomes a byte access when only some of its bits matter (18.1.2: writes only). C allows it, but the ESP32 faults on a byte access to instruction RAM, where IDF's heap keeps headers it reads as plain words. gcc narrows some reads at `-O2` as well, never the ones the heap makes. QEMU doesn't fault, so only the chip shows it. | `volatile` access keeps the word: a port uses `idf.reg_*` for anything in instruction RAM |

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
