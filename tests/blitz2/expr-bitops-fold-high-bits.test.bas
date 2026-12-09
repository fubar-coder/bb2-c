; expr-bitops-fold-high-bits - a defect of the port (#1303) found by the
; tests of BitTst, BitSet, BitClr and BitChg (#1295): BitSet and BitChg of
; a constant whole number of the Byte class (0) with the bit number 15, 31
; or 63 fold to a Word or cut value (0 BitSet 15 is -32768, 0 BitSet 31 and
; 0 BitChg 31 are 0) where the variable form (l.l=0 : l BitSet k) gives
; 32768 and $80000000.  The original gives the correct values (blitz2 1.95
; with the CD's libraries, measured).
; Correct: the values of the checks.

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
