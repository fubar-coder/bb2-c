; compiler-point-literal-overflow (#1239) - a whole part of 2^31-1 with a point.
; The original refuses a number written with a point or an exponent whose
; whole part or fraction is 8388608 or more ("Numeric Over Flow": both
; 2147483647.0 and 2.147483647e9), although the value is in the range of
; a Float.
; Correct: the literal compiles to its value rounded to the nearest Float
; (2^31, $80000060), as the reference literal does; a literal that is
; exactly a Float keeps its value (case unchanged), and every literal is
; the nearest Float of its text (1.3 $A6666641, the original's path
; $A6666741: a declared deviation, kind B).
!TestCase{point_literal}
  rf.f=2147483647.0
  rg.f=2.147483647e9
  !CheckEq{Peek.l(&rf),Peek.l(&rg),"literal"}
  !CheckEq{Peek.l(&rf),$80000060,"bits"}
!EndTestCase

!TestCase{unchanged}
  rf.f=1.5 : !CheckEq{Peek.l(&rf),$C0000041,"p1_5"}
  rf=0.1 : !CheckEq{Peek.l(&rf),$CCCCCD3D,"p0_1"}
  rf=8388607.0 : !CheckEq{Peek.l(&rf),$FFFFFE57,"p8388607"}
  rf=.25 : !CheckEq{Peek.l(&rf),$8000003F,"p_25"}
  rf=1e10 : !CheckEq{Peek.l(&rf),$9502F962,"e10"}
  rf=1.0e5 : !CheckEq{Peek.l(&rf),$C3500051,"p1_0e5"}
  rf=32767.9999 : !CheckEq{Peek.l(&rf),$80000050,"p32767_9999"}
  rf=1.3 : !CheckEq{Peek.l(&rf),$A6666641,"p1_3"}
  ; a fraction of value 0 with more than 9 digits
  rf=1.0000000000 : !CheckEq{Peek.l(&rf),$80000041,"zero_fraction"}
!EndTestCase
