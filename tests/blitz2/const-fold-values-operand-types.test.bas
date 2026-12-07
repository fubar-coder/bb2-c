; const-fold-values-operand-types - the variable forms of const-fold-values
; that the port types by their operands (the operand-only type system,
; #1235, an extension of the port; OpenSpec change constant-fold-pass-values,
; task 1.1, slice 0).  The original types an expression by its destination
; and reads a Float variable beside a Long or a whole quotient as a Quick:
; its variable forms are its constant forms (1.3 cut to 16.16), where the
; port multiplies the Float 1.3 by the Long; the values of the port do not
; change with the change.  The constant forms are in
; const-fold-values-point-literals (case guard_quick).
; Correct: the values of the checks, those of the previous compiler.

!TestCase{pi_quick_variable}
  ; the variable form of (2*Pi)*(4/200) of LINE_TORUS1-6 (the constant form:
  ; const-fold-values-point-literals, case pi_quick); orig pv1 $202B
  p.f=Pi : pv1.q=(2*p)*(4/200)
  !CheckEq{Peek.l(&pv1),$00002026,"pv1"}
!EndTestCase

!TestCase{guard_quick_variable}
  ; the variable forms (gqg*) multiply the Float 1.3 by a Long.  The
  ; original's variable forms are its constant forms (1.3 cut to 16.16:
  ; gqg1 $FFFC199C, gqg2 $3E664, gqg3 $FFF30008, gqg4 $3E664, gqg5 $FFFC199C,
  ; gqg6 $CFFF8)
  l1.l=3 : l2.l=-3 : l3.l=10
  gqg1.q=-1.3*l1 : gqg2.q=-1.3*l2 : gqg3.q=-1.3*l3
  gqg4.q=1.3*l1 : gqg5.q=1.3*l2 : gqg6.q=1.3*l3
  !CheckEq{Peek.l(&gqg1),$FFFC199A,"gqg1"}
  !CheckEq{Peek.l(&gqg2),$0003E666,"gqg2"}
  !CheckEq{Peek.l(&gqg3),$FFF30000,"gqg3"}
  !CheckEq{Peek.l(&gqg4),$0003E666,"gqg4"}
  !CheckEq{Peek.l(&gqg5),$FFFC199A,"gqg5"}
  !CheckEq{Peek.l(&gqg6),$000D0000,"gqg6"}
!EndTestCase
