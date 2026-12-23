target datalayout = "e-m:e-p:32:32-v1:8:8-i64:64-i128:128-n32"
target triple = "xtensa-esp-unknown-elf"
@s = private constant [2 x i8] c"a\00"
define private void @helper(ptr %p) noinline { store volatile i32 1, ptr %p
 ret void }
define void @user(ptr %p) { call void @helper(ptr %p)
 call void @ext(ptr @s)
 ret void }
declare void @ext(ptr)
