target datalayout = "e-m:e-p:32:32-i8:8:32-i16:16:32-i64:64-n32"
target triple = "xtensa-esp-unknown-elf"
define i32 @mm(ptr %p, i8 %x) {
  %a = load <16 x i8>, ptr %p, align 1
  %i = insertelement <16 x i8> poison, i8 %x, i64 0
  %b = shufflevector <16 x i8> %i, <16 x i8> poison, <16 x i32> zeroinitializer
  %m = icmp eq <16 x i8> %a, %b
  %r = bitcast <16 x i1> %m to i16
  %z = zext i16 %r to i32
  ret i32 %z
}
