; expr-fold-shift-quick (#1236) - a constant shift beside a Quick gives
; the value of its variable form.  The typing pass computed 0 for 3 LSR 3,
; but the code kept the build's fold, done under the type so far as a
; 16.16 shift (3.0 >> 3 = .375), because the check of the build's code
; (p5consteq, p5constapply) compared only the constant's type, not its
; value: NPrint qa+3 LSR 3 printed 1.625, (3 LSR 3)+qa 1.25.
; Correct (spec compiler/expression-types, "A constant expression gives
; the value of its variable form"; the user's answer of 2026-11-27 on the
; constant shift beside a Quick: shifts bind more tightly than + and *,
; 3 LSR 3 is 0, folding and the variable form give identical results):
; 1.25, 0, false, 1 in every shape and order, as with Byte variables; under
; a Quick destination the shift exception (a right shift at the top or
; through + - with 16 fraction bits) gives .375 to both forms: 1.625.
!TestCase{printed}
  qa=1.25 : b3.b=3 : c3.b=3
  NPrint qa+3 LSR 3
  NPrint qa+b3 LSR c3
  NPrint (3 LSR 3)+qa
  NPrint (b3 LSR c3)+qa
  NPrint qa*(3 LSR 3)
  NPrint qa*(b3 LSR c3)
!EndTestCase

!TestCase{conditions_and_destinations}
  qa=1.25 : qb=1.75 : b3.b=3 : c3.b=3
  rl.l=0
  If qa+(3 LSR 3)>1.5 Then rl=1
  !CheckEq{rl,0,"if_constants"}
  If qa+(b3 LSR c3)>1.5 Then rl=1
  !CheckEq{rl,0,"if_variables"}
  xl.l=(qa+(3 LSR 3)>1.5)
  !CheckEq{xl,0,"x_compare_constants"}
  yl.l=(qa+(b3 LSR c3)>1.5)
  !CheckEq{yl,0,"y_compare_variables"}
  xw.w=qb+(3 LSR 3)
  !CheckEq{xw,1,"x_word_constants"}
  yw.w=qb+(b3 LSR c3)
  !CheckEq{yw,1,"y_word_variables"}
  qz=0.25
  rl=0
  If qz>(3 LSR 3) Then rl=1
  !CheckEq{rl,1,"if_compare_constants"}
  rl=0
  If qz>(b3 LSR c3) Then rl=1
  !CheckEq{rl,1,"if_compare_variables"}
  xl=(qz>(3 LSR 3))
  !CheckEq{xl,-1,"x_compare_alone_constants"}
  yl=(qz>(b3 LSR c3))
  !CheckEq{yl,-1,"y_compare_alone_variables"}
  xq.q=qa+3 LSR 3
  !CheckQEq{xq,1.625,"x_quick_shift_exception"}
  yq.q=qa+b3 LSR c3
  !CheckQEq{yq,1.625,"y_quick_shift_exception"}
!EndTestCase
