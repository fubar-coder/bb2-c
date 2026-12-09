; const-fold-values-quick-class - the variable forms of a Quick quotient
; below a Float top (OpenSpec change constant-fold-pass-values, task 1.1,
; slice 0): the quotient is a 48.16 value converted to a Float as a Quick
; variable of its value (#1289, OpenSpec change q48-to-float).  The
; original computes these lines in Float and gives other values (kv1
; $AAAAAB40, kv2 $80000041, kv3 $C30C313C: its folded values), the
; difference of #1235, so the test runs on the port only.
; The constant forms are in const-fold-values-point-literals (case
; float_quick_class).
; Correct: the values of the checks.

!TestCase{float_quick_class_variable}
  ka.q=1.0 : kb.q=3.0 : kc.q=7.0
  kv1.f=ka/kb+ka/kb : kv2.f=ka/kb*3 : kv3.f=ka/kb/kc
  !CheckEq{Peek.l(&kv1),$AAAA0040,"kv1"}
  !CheckEq{Peek.l(&kv2),$FFFF0040,"kv2"}
  !CheckEq{Peek.l(&kv3),$C30B6E3C,"kv3"}
!EndTestCase
