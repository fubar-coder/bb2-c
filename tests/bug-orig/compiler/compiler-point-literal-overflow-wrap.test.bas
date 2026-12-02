; compiler-point-literal-overflow-wrap (#1239) - literals whose digits wrap a Long.
; The original reads the digits of a number with a point into a Long and
; checks its shifts but not its adds: a whole part from 2^32 wraps
; (4294967296.0 is 0), a fraction too (1.4294967296 is 1.0); the divisor
; 10^digits of a fraction wraps from 10 digits (0.0000000001 is about
; 7.09e-10, $C2F09922).  These compile without an error, to wrong values.
; Correct: the value rounded to the nearest Float: 2^32 ($80000061),
; 1.4294967296 ($B6F9C041), 1e-10 ($DBE6FF1F).
!TestCase{wrap}
  rf.f=4294967296.0 : !CheckEq{Peek.l(&rf),$80000061,"whole_2p32"}
  rf=1.4294967296 : !CheckEq{Peek.l(&rf),$B6F9C041,"fraction_carry"}
  rf=0.0000000001 : !CheckEq{Peek.l(&rf),$DBE6FF1F,"divisor_10_digits"}
!EndTestCase
