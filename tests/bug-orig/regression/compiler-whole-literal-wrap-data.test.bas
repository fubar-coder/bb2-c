; compiler-whole-literal-wrap-data (#1248, #1328) - a Data value of 2^32
; and more: Data.l 4294967297 stores 1, as in the original (Data reads the
; number with the same reader).  #1248 refused it ("Numeric Over Flow");
; since #1328 a Data.l value keeps its low 32 bits with the warning
; decwrap (compiler-cli warn_decwrap).
; A port regression test of #1328: the original gives the same value.
.whole_data
  Data.l 4294967297

!TestCase{whole_wrap_data}
  Restore whole_data
  Read r.l
  !CheckEq{r,1,"r_wrapped"}
!EndTestCase
