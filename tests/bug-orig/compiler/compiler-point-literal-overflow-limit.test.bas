; compiler-point-literal-overflow-limit (#1239) - the whole part 2^23, the first one refused.
; BUG(orig) (#1239): fetchnum refuses a whole part of 8388608 or more in a
; number written with a point or an exponent ("Numeric Over Flow"), although
; the value is in the range of a Float; 2.147483647e9 compiles.
; Correct: the literal compiles to its value rounded to the nearest FFP
; value, as the reference literal does.
!TestCase{point_literal}
  rf.f=8388608.0
  rg.f=8388608
  !CheckEq{rf,rg,"literal"}
!EndTestCase
