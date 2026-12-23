target triple = "xtensa-esp-unknown-elf"
@name = private unnamed_addr constant [4 x i8] c"abc\00", align 1
@site = constant { i32, i32 } { i32 sub (i32 ptrtoint (ptr @name to i32), i32 ptrtoint (ptr @site to i32)), i32 7 }, align 4
