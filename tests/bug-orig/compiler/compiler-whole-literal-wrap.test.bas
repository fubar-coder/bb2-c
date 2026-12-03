; compiler-whole-literal-wrap (#1248) - a whole number of 2^32 and more.
; BUG(orig) (#1248): the reader (fetchdec) checks the shifts of its
; Long but not its adds, so a whole literal whose add carries wraps
; silently: r.l=4294967296 is 0.
; Correct: "Numeric Over Flow" at the line of the literal (spec
; compiler/expression-types, "A whole literal that does not fit a Long
; is refused"); nothing runs.
!TestCase{whole_wrap}
  r.l=4294967296
  !CheckEq{r,0,"r_wrapped"}
!EndTestCase
