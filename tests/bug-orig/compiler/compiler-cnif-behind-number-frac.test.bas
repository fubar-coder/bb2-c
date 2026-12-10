; compiler-cnif-behind-number-frac (#1363) - a CNIF behind a number with a
; fraction: the original evaluates the condition into the number's
; register, -1 with the fraction's digits does not fit the Quick, the
; compile error "Numeric Over Flow".
; Correct (decided 2026-12-10): the number keeps its value, 1.5.
DEFTYPE .l
!TestCase{quick}
  q.q = 1.5 CNIF 3=3
  CEND
  !CheckQEq{q,1.5,"value"}
!EndTestCase
