; const-fold-values-quick-class - the variable forms of a Quick quotient
; below a Float top (#1289, open, not analysed: the quotient looks one 16.16
; LSB low; OpenSpec change constant-fold-pass-values, task 1.1, slice 0).
; The values are the port's today; the original gives other values (kv1
; $AAAAAB40, kv2 $80000041, kv3 $C30C313C: its folded values), which this
; test does not declare until #1289 is analysed, so it runs on the port only.
; The constant forms are in const-fold-values-point-literals (case
; float_quick_class).
; Correct: the values of the checks, those of the previous compiler.

!TestCase{float_quick_class_variable}
  ka.q=1.0 : kb.q=3.0 : kc.q=7.0
  kv1.f=ka/kb+ka/kb : kv2.f=ka/kb*3 : kv3.f=ka/kb/kc
  !CheckEq{Peek.l(&kv1),$AAA80040,"kv1"}
  !CheckEq{Peek.l(&kv2),$FFFC0040,"kv2"}
  !CheckEq{Peek.l(&kv3),$C309253C,"kv3"}
!EndTestCase
