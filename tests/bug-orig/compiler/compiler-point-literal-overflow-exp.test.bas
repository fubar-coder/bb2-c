; compiler-point-literal-overflow-exp (#1239) - an exponent form with a whole part of 9000000.
; The original refuses a number written with an exponent whose whole part
; is 8388608 or more ("Numeric Over Flow"), although the value is in the
; range of a Float.
; Correct: the literal compiles to its value rounded to the nearest Float
; (90000000, $ABA9505B), as the reference literal does.
!TestCase{point_literal}
  rf.f=9000000e1
  rg.f=9e7
  !CheckEq{Peek.l(&rf),Peek.l(&rg),"literal"}
  !CheckEq{Peek.l(&rf),$ABA9505B,"bits"}
!EndTestCase
