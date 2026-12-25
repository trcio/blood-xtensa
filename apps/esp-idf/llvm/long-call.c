/* Espressif's 22.1.4 and 18.1.2 load the callee's address and call through a register, and leave out the
   R_XTENSA_ASM_EXPAND that gcc's assembler puts on such a call. GNU ld shortens only what is marked, so each call takes
   10 bytes in the image, where gcc's takes 3 as a call8. A `call8` of LLVM's own (`short_call`) is no way out: the
   link fails with "call target out of range" where the callee is over 512 KiB away.
   clang --target=xtensa-esp-elf -mcpu=esp32 -Os -c long-call.c && xtensa-esp32-elf-objdump -dr long-call.o */
int callee(int);
int caller(int x) { return callee(x) + 1; }
