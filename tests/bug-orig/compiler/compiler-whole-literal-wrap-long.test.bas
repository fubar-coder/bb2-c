; compiler-whole-literal-wrap-long (#1248) - an 11-digit whole number
; that wraps twice.
; BUG(orig) (#1248): the wrapped value goes on into the next digit, so
; r.l=47244640255 is -1.
; Correct: "Numeric Over Flow" at the line of the literal; nothing runs.
!TestCase{whole_wrap_long}
  r.l=47244640255
  !CheckEq{r,-1,"r_wrapped"}
!EndTestCase
