; compiler-whole-literal-wrap-long (#1248, #1328) - an 11-digit whole
; number that wraps twice: r.l=47244640255 is -1, as in the original (the
; wrapped value goes on into the next digit; no shift of its reading
; overflows).  #1248 refused it ("Numeric Over Flow"); since #1328 its low
; 32 bits with the warning decwrap (compiler-cli warn_decwrap).
; A port regression test of #1328: the original gives the same value.
!TestCase{whole_wrap_long}
  r.l=47244640255
  !CheckEq{r,-1,"r_wrapped"}
!EndTestCase
