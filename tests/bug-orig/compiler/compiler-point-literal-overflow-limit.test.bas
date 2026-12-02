; compiler-point-literal-overflow-limit (#1239) - the whole part 2^23, the first one refused.
; The original refuses a number written with a point or an exponent whose
; whole part or fraction is 8388608 or more ("Numeric Over Flow"),
; although the value is in the range of a Float.
; Correct: the literal compiles to its value rounded to the nearest Float,
; as the reference literal does: 8388608 ($80000058); 5000000000
; ($9502F961); the largest Float 2^63-2^39 ($FFFFFF7F); 16777217 lies
; between the Floats 16777216 and 16777218 and rounds up, as the Long
; 16777217 does ($80000159).
!TestCase{point_literal}
  rf.f=8388608.0
  rg.f=8388608
  !CheckEq{Peek.l(&rf),Peek.l(&rg),"literal"}
  !CheckEq{Peek.l(&rf),$80000058,"bits"}
!EndTestCase

!TestCase{large}
  rf.f=5000000000.0 : !CheckEq{Peek.l(&rf),$9502F961,"whole_5e9"}
  rf=9223371487098961920.0 : !CheckEq{Peek.l(&rf),$FFFFFF7F,"largest"}
!EndTestCase

!TestCase{tie}
  l.l=16777217
  rf.f=16777217.0
  rg.f=l
  !CheckEq{Peek.l(&rf),Peek.l(&rg),"as_the_long"}
  !CheckEq{Peek.l(&rf),$80000159,"bits"}
!EndTestCase
