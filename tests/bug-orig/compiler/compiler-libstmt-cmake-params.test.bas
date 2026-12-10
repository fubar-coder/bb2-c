; compiler-libstmt-cmake-params (#1357) - a library statement with a size
; specifier whose first parameter follows the token without a blank and
; starts with a constant maker ~expr~, with another ~expr~ in a later
; parameter: the original reads the first character after the token for
; the size, backs up into the constant's text and scans the parameters
; from there; the scan puts the later constant's text into the same
; buffer and the parameters are read from it: "Not Enough Parameters".
; Correct (decided 2026-12-10): the statement compiles as with a blank.
DEFTYPE .l
!TestCase{poke_cmake}
  r = 0 : Poke~0~+&r,~7~
  !CheckEq{r,7,"poke"}
  r = 0 : Poke~0~+&r,~1~~2~
  !CheckEq{r,12,"digits"}
  r = 0 : Poke~0~+&r,~3~*2
  !CheckEq{r,6,"product"}
  r = 0 : Poke~2~-2+&r,1+~4~
  !CheckEq{r,5,"sum"}
  r = 0 : Poke~0~+&r,7
  !CheckEq{r,7,"control_one"}
  r = 0 : Poke ~0~+&r,~7~
  !CheckEq{r,7,"control_blank"}
!EndTestCase
