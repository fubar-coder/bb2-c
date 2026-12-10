; compiler-cnif-behind-number (#1363) - a CNIF on the line of a number,
; behind it: getchar3 skips the blanks behind the number and reaches the
; CNIF token while the number is still being read; the original evaluates
; the condition into the number's register and the number becomes the
; condition's value (-1 or 0).
; Correct (decided 2026-12-10): the number keeps its value.  CSIF fetches
; no number (control).
DEFTYPE .l
!TestCase{cnif_number}
  x = 5 CNIF 1=1
  CEND
  !CheckEq{x,5,"true"}
  x = 5 CNIF 7=7
  CEND
  !CheckEq{x,5,"true_seven"}
  x = 5 CNIF 1=0
  x = 9
  CEND
  !CheckEq{x,5,"false"}
  x = 12 CNIF 300=300
  CEND
  !CheckEq{x,12,"digits"}
!EndTestCase
!TestCase{csif_number}
  x = 5 CSIF "a"="a"
  CEND
  !CheckEq{x,5,"true"}
!EndTestCase
