; compiler-concomstack-depth40 (#1269) - 40 nested CNIF 1=1, each on its own line.
; concomstack holds 32 levels; blitz2.s:12340 pushed without a bound check,
; so the 33rd and later nested CNIF/CSIF wrote behind it into concomsp,
; oldqflag, lastconloc, lastconop and from the 39th into firstfor.
; Correct: "CNIF/CSIF Nested too Deep" at the line of the 33rd.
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
CEND
CEND
CEND
CEND
CEND
CEND
CEND
CEND
