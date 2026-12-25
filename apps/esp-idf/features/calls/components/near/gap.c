/* 600 KB of flash code that never runs. A call8 reaches 512 KB, so nothing before it reaches what comes after.
   It loads a word, like most functions, because the Xtensa linker lays out the code that has none after all the rest. */
__asm__(".section .text.calls_gap, \"ax\", @progbits\n"
        ".literal_position\n"
        ".literal .Lcalls_gap, calls_gap\n"
        ".align 4\n"
        ".global calls_gap\n"
        "calls_gap:\n"
        "entry sp, 32\n"
        "l32r a2, .Lcalls_gap\n"
        "retw\n"
        ".skip 600 * 1024\n"
        ".previous\n");
