/* Espressif's 22.1.4 writes the count of leading zeros out in shifts and masks, 40 instructions, though its own target
   features say +nsa: the ESP32 has nsau for it. 18.1.2 and gcc use that.
   clang --target=xtensa-esp-elf -mcpu=esp32 -O2 -S leading-zeros.c */
unsigned highest_bit(unsigned n) { return 31 - __builtin_clz(n); }
