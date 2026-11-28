; expr-fold-division (#1225) - a constant expression with / gives the
; value of its variable form.  The fold computed a constant subtree with
; the exact quotient (1.25/3 as 5/12), where the variable form computes in
; its classes: 1.25 is a Quick (exact in 16.16), so 1.25/3 is a 48.16
; quotient cut down to 1/65536 (Q1), 1-1.25/3 the 48.16 value
; 38230/65536, rounded down to 0 under a Long.
; Correct (spec compiler/expression-types, "A constant expression gives
; the value of its variable form", the scenario "Division (#1225)"): the
; constant form and the variable form (each constant a variable of its
; type: 1.25 a Quick, 3 a Byte) give the same value under every
; destination, also with a Mod of two constants inside.
!TestCase{division}
  q=1.25 : b1.b=1 : b3.b=3
  xl.l=1-1.25/3
  !CheckEq{xl,0,"x_constants"}
  yl.l=b1-q/b3
  !CheckEq{yl,0,"y_variables"}
  xq.q=1-1.25/3
  !CheckEq{Peek.l(&xq),38230,"x_quick_constants"}
  yq.q=b1-q/b3
  !CheckEq{Peek.l(&yq),38230,"y_quick_variables"}
!EndTestCase

!TestCase{print_division}
  q=1.25 : b1.b=1 : b3.b=3
  NPrint 1-1.25/3
  NPrint b1-q/b3
!EndTestCase

; a Mod of two constants inside the division: 5.25 Mod 2 is the Quick
; 1.25, its quotient by 100000 below 1/65536 cut down to 0
!TestCase{mod_inside}
  q=5.25 : b1.b=1 : b2.b=2 : b3.b=3 : l1.l=100000
  xl.l=1-(5.25 Mod 2)/3
  !CheckEq{xl,0,"x_long_constants"}
  yl.l=b1-(q Mod b2)/b3
  !CheckEq{yl,0,"y_long_variables"}
  xw.w=1-(5.25 Mod 2)/100000
  !CheckEq{xw,1,"x_word_constants"}
  yw.w=b1-(q Mod b2)/l1
  !CheckEq{yw,1,"y_word_variables"}
  xb.b=1-(5.25 Mod 2)/100000
  !CheckEq{xb,1,"x_byte_constants"}
  yb.b=b1-(q Mod b2)/l1
  !CheckEq{yb,1,"y_byte_variables"}
!EndTestCase

; under a Quick destination the 48.16 quotient's last bits (2/65536)
!TestCase{quick_precision}
  q=5.25 : b2.b=2 : l4.l=40000
  xq.q=(5.25 Mod 2)/40000
  !CheckEq{Peek.l(&xq),2,"x_constants"}
  yq.q=(q Mod b2)/l4
  !CheckEq{Peek.l(&yq),2,"y_variables"}
!EndTestCase
