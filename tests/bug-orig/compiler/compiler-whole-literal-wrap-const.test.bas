; compiler-whole-literal-wrap-const (#1248) - a constant of 2^32 and
; more.
; BUG(orig) (#1248): #c= evaluates the number with the same reader, so
; #c=4294967297 defines 1.
; Correct: "Numeric Over Flow" at the line of the literal; nothing runs.
#c=4294967297

!TestCase{whole_wrap_const}
  r.l=#c
  !CheckEq{r,1,"r_wrapped"}
!EndTestCase
