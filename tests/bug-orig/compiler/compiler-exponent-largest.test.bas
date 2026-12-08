; compiler-exponent-largest (#1294) - a number with an exponent from about
; 9.0E+18 to 9.22E+18.
; The original multiplies the mantissa by the power of ten (SPMul by
; facts[18]); the exponent of the product reaches $80 before the product
; is normalized, and SPMul saturates: the literal is the largest Float
; ($FFFFFF7F, 9.223371E+18), although its value is below it.
; Correct: the literal compiles to its value rounded to the nearest Float:
; 9E+18 $F9CCD97F, 9.2E+18 $FF59EF7F, 9.22E+18 $FFE80A7F; with its minus
; sign and in Data alike.
.float_data
  Data.f 9E+18

!TestCase{exponent_18}
  rf.f=9E+18 : !CheckEq{Peek.l(&rf),$F9CCD97F,"e9"}
  rf=9.2E+18 : !CheckEq{Peek.l(&rf),$FF59EF7F,"e9_2"}
  rf=9.22E+18 : !CheckEq{Peek.l(&rf),$FFE80A7F,"e9_22"}
  rf=-9E+18 : !CheckEq{Peek.l(&rf),$F9CCD9FF,"minus_e9"}
  Restore float_data
  Read rg.f
  !CheckEq{Peek.l(&rg),$F9CCD97F,"data_e9"}
!EndTestCase
