; const-point-fold-word (#1326) - a Float-class constant fold whose exact
; value is whole (16777217.0+0, 16777216.0+1, 16777217.0*1) under a Word
; or Byte destination is that value's low 16 or 8 bits (spec
; compiler/expression-types, "A Float-class constant expression is
; computed with the written decimal values").  The port converted the
; fold from its Float first and, as the Float (16777218) does not fit a
; Word, left the conversion to run time: w.w=16777217.0+0 was 2 (with
; overflow checking "OverFlow Error"), while l.l=16777217.0+0 was
; 16777217.  blitz2 1.95 and 2.10 refuse such a literal ("Numeric Over
; Flow"), so the test has port cells only.
; Correct: the low bits of the exact value, no "OverFlow Error".

!TestCase{word_destination}
  w1.w=16777217.0+0
  w2.w=16777216.0+1
  w3.w=16777217.0*1
  w4.w=-16777217.0+0
  w5.w=100000001.0+0
  w6.w=33554435.0-0
  !CheckEq{w1,1,"sum"}
  !CheckEq{w2,1,"sum_of_two"}
  !CheckEq{w3,1,"product"}
  !CheckEq{w4,-1,"negative"}
  !CheckEq{w5,-7935,"e8"}
  !CheckEq{w6,3,"e25"}
!EndTestCase

!TestCase{byte_destination}
  b1.b=16777217.0+0
  b2.b=16777216.0+1
  b3.b=16777217.0*1
  b4.b=-16777217.0+0
  b5.b=100000001.0+0
  b6.b=33554435.0-0
  !CheckEq{b1,1,"sum"}
  !CheckEq{b2,1,"sum_of_two"}
  !CheckEq{b3,1,"product"}
  !CheckEq{b4,-1,"negative"}
  !CheckEq{b5,1,"e8"}
  !CheckEq{b6,3,"e25"}
!EndTestCase

; controls that stay: the Long destination (the exact value already), a
; fold that fits a Word
!TestCase{controls}
  l1.l=16777217.0+0
  w7.w=100.5+0.5
  !CheckEq{l1,16777217,"long"}
  !CheckEq{w7,101,"word_fits"}
!EndTestCase
