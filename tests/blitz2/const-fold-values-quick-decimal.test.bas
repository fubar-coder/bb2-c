; const-fold-values-quick-decimal - the decimal reading of Quick constants
; (#1250, fixed in the port; OpenSpec change constant-fold-pass-values, task
; 1.1, slice 0).  The port reads a point literal under a Quick by its
; decimal digits cut to 16.16; the original cuts the literal's FFP value
; (blitz2 1.95 with the CD's libraries: the declared deviations).  The
; variable forms read the FFP value in both.
; Correct: the values of the checks, those of the previous compiler.

!TestCase{quick_unchanged}
  ; D2f keeps these (the block's value is the decimal value cut, #1250's
  ; digits for the lone literal): the variable form reads the FFP value;
  ; orig (the FFP value cut): q1 $75304D00, q2 $80010000, q3 $80199A,
  ; q4 $682A6680, q5 $75316640
  q1.q=30000.3+0 : q2.q=1-32767.9999 : q3.q=128.1+0 : q4.q=13333.2*2
  q5.q=20000.7+10000.7
  !CheckEq{Peek.l(&q1),$75304CCC,"q1"}
  !CheckEq{Peek.l(&q2),$80010007,"q2"}
  !CheckEq{Peek.l(&q3),$00801999,"q3"}
  !CheckEq{Peek.l(&q4),$682A6666,"q4"}
  !CheckEq{Peek.l(&q5),$75316666,"q5"}
!EndTestCase

!TestCase{quick_unchanged_variable}
  a.f=30000.3 : b.f=32767.9999 : c.f=128.1 : d.f=13333.2 : e.f=20000.7
  g.f=10000.7
  vu1.q=a+0 : vu2.q=1-b : vu3.q=c+0 : vu4.q=d*2 : vu5.q=e+g
  !CheckEq{Peek.l(&vu1),$75304D00,"vu1"}
  !CheckEq{Peek.l(&vu2),$80010000,"vu2"}
  !CheckEq{Peek.l(&vu3),$0080199A,"vu3"}
  !CheckEq{Peek.l(&vu4),$682A6680,"vu4"}
  !CheckEq{Peek.l(&vu5),$75316680,"vu5"}
!EndTestCase

!TestCase{quick_decimal_hundred}
  ; q4.q=100.3*2: the port cuts the digits of 100.3 to 16.16 ($C89998), the
  ; original its FFP value ($C8999A, as the variable form vq4).  D2f
  ; (const-fold-values-point-literals) gives $C89999 for the constant form
  q4.q=100.3*2
  d.f=100.3 : vq4.q=d*2
  !CheckEq{Peek.l(&q4),$00C89998,"q4"}
  !CheckEq{Peek.l(&vq4),$00C8999A,"vq4"}
!EndTestCase
