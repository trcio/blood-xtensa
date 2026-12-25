; What `clang -S` prints for the ESP32 is not what `clang -c` makes, in two places. In 22.1.4:
; - `.literal .LCPI1_0, x-1` has no quotes round the name `x-1`, which .weak, .type and call8 do have, so any
;   assembler reads "x minus 1".
; - The words of `second` are printed before `.section .iram1.second`, so an assembler puts them with `first`:
;   GNU's in .literal.first, in flash, for code in instruction RAM.
; clang --target=xtensa-esp-unknown-elf -mcpu=esp32 -Os -ffunction-sections -S literal-text.ll
target datalayout = "e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32"
target triple = "xtensa-esp-unknown-elf"
@"x-1" = external global i32
define ptr @first() { ret ptr null }
define ptr @second() section ".iram1.second" { ret ptr @"x-1" }
