; expr-bitops-point - a constant with a point as the bit number of BitTst,
; BitSet, BitClr and BitChg is the Quick variable of its value, rounded down
; (an extension of the port, the user's decision of 2026-12-08, OpenSpec
; change constant-fold-pass-values task 7.4; the compiler warns constfrac):
; 5 BitSet 1.5 is 7, as with the Quick variable qk=1.5 (the case
; quick_bit_number of expr-bitops, which the original compiles too).  The original refuses the constant with
; a point as an operand of a bit operator ("Illegal Operator for Type"):
; its compile result is the declared deviation of its cells.
; Correct: the values of the checks.

!TestCase{point_constant}
  pa.w=5 : qk.q=1.5
  rl.l=5 BitSet qk
  !CheckEq{rl,7,"quick_variable"}
  rl=5 BitSet 1.5
  !CheckEq{rl,7,"const_const"}
  rl=pa BitSet 1.5
  !CheckEq{rl,7,"var_const"}
  rl=pa BitClr 0.5
  !CheckEq{rl,4,"clr_half"}
  rl=pa BitChg 2.75
  !CheckEq{rl,1,"chg_two_and_three_quarters"}
!EndTestCase
