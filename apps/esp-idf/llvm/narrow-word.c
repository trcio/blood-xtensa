// Reads and writes of a whole word through a plain pointer. The ESP32 takes nothing but 32-bit accesses
// to instruction RAM, where IDF's heap keeps block headers it tests just like this.
//   clang 22.1.4 --target=xtensa-esp-elf -mcpu=esp32 -O0 or -O2   is_free: l8ui   set_low: s8i
//   clang 18.1.2, the same                                       is_free: l32i   set_low: s8i
//   xtensa-esp32-elf-gcc -O0 or -O2                              l32i and s32i throughout
// Through a volatile pointer both compilers keep the word.
int g(void);
int is_free(unsigned *header) { return (*header & 1) ? g() : 0; }
void set_low(unsigned *word) { *word = (*word & ~255u) | 17; }
int is_free_volatile(volatile unsigned *header) { return (*header & 1) ? g() : 0; }
void set_low_volatile(volatile unsigned *word) { *word = (*word & ~255u) | 17; }
