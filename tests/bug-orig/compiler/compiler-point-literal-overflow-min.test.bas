; compiler-point-literal-overflow-min (#1239) - a negative whole part of 2^31 with a point.
; BUG(orig) (#1239): fetchnum refuses a whole part of 8388608 or more in a
; number written with a point or an exponent ("Numeric Over Flow"), although
; the value is in the range of a Float; 2.147483647e9 compiles.
; Correct: the literal compiles to its value rounded to the nearest FFP
; value, as the reference literal does.
!TestCase{point_literal}
  rf.f=-2147483648.0
  rg.f=-2.147483648e9
  !CheckEq{rf,rg,"literal"}
!EndTestCase
