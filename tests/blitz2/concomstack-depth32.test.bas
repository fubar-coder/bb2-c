; concomstack-depth32 (boundary of the fix) (#1269) - 32 nested CNIF 1=1, each on its own line.
; concomstack holds 32 levels; blitz2.s:12340 pushed without a bound check,
; so the 33rd and later nested CNIF/CSIF wrote behind it into concomsp,
; oldqflag, lastconloc, lastconop and from the 39th into firstfor.
; Correct: 32 levels compile and run.
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
CNIF 1=1
!TestCase{cnif_depth}
  !CheckEq{1,1,"inside"}
!EndTestCase
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
