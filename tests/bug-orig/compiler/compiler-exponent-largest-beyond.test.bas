; compiler-exponent-largest-beyond (#1294) - a number with an exponent
; above the largest Float (9.223371E+18).
; The original multiplies the mantissa by the power of ten (SPMul by
; facts[18]), and SPMul saturates: 9.5E+18 is the largest Float
; ($FFFFFF7F) without an error, although it is above it (1E+19 is
; refused, its exponent is above 18).
; Correct: "Numeric Over Flow" at its line (spec
; compiler/expression-types, "The largest Float and beyond"), as for
; 10000000000000000000.0; nothing runs.
!TestCase{beyond_float}
  rf.f=9.5E+18
!EndTestCase
