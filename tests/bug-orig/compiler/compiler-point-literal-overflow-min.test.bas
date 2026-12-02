; compiler-point-literal-overflow-min (#1239) - a negative whole part of 2^31 with a point.
; The original refuses a number written with a point or an exponent whose
; whole part or fraction is 8388608 or more ("Numeric Over Flow": both
; 2147483648.0 and 2.147483648e9), although the value is in the range of
; a Float.
; Correct: the literal compiles to its value rounded to the nearest Float
; (-2^31, $800000E0), as the reference literal does.
!TestCase{point_literal}
  rf.f=-2147483648.0
  rg.f=-2.147483648e9
  !CheckEq{Peek.l(&rf),Peek.l(&rg),"literal"}
  !CheckEq{Peek.l(&rf),$800000E0,"bits"}
!EndTestCase
