; compiler-point-literal-overflow-exp (#1239) - an exponent form with a whole part of 9000000.
; BUG(orig) (#1239): fetchnum refuses a whole part of 8388608 or more in a
; number written with a point or an exponent ("Numeric Over Flow"), although
; the value is in the range of a Float; 2.147483647e9 compiles.
; Correct: the literal compiles to its value rounded to the nearest FFP
; value, as the reference literal does.
!TestCase{point_literal}
  rf.f=9000000e1
  rg.f=9e7
  !CheckEq{rf,rg,"literal"}
!EndTestCase
