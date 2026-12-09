; expr-bitops-fold-high-bits (#1303) - BitSet and BitChg of a constant
; whole number of the Byte class (0) with the bit number 15, 31 or 63.  The
; fold wrapped the value in the class of the node, which the typing gave
; one step wider than the operands, so 0 BitSet 15 was -32768 and 0 BitSet
; 31 and 0 BitChg 31 were 0, where the variable form (l.l=0 : l BitSet k)
; gives 32768 and $80000000.  A defect of the port (found with #1295), not
; of the original.
; Correct: the values of the checks, those of blitz2 1.95 with the CD's
; libraries: BitSet, BitClr and BitChg give a Long of any operands, folded
; too.

!TestCase{fold_high_bits}
  rl.l=0 BitSet 15
  !CheckEq{rl,$8000,"set_15"}
  rl=0 BitSet 31
  !CheckEq{rl,$80000000,"set_31"}
  rl=0 BitSet 63
  !CheckEq{rl,$80000000,"set_63"}
  rl=0 BitChg 15
  !CheckEq{rl,$8000,"chg_15"}
  rl=0 BitChg 31
  !CheckEq{rl,$80000000,"chg_31"}
!EndTestCase
