; compiler-whole-literal-wrap-data (#1248) - a Data value of 2^32 and
; more.
; BUG(orig) (#1248): Data reads the number with the same reader, so
; Data.l 4294967297 stores 1.
; Correct: "Numeric Over Flow" at the line of the literal; nothing runs.
.whole_data
  Data.l 4294967297

!TestCase{whole_wrap_data}
  Restore whole_data
  Read r.l
  !CheckEq{r,1,"r_wrapped"}
!EndTestCase
