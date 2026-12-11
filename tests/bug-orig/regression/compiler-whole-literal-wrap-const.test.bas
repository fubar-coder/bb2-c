; compiler-whole-literal-wrap-const (#1248, #1328) - a # constant of 2^32
; and more: #c=4294967297 defines 1, as in the original (#c= evaluates the
; number with the same reader).  #1248 refused it ("Numeric Over Flow");
; since #1328 its low 32 bits with the warning decwrap (compiler-cli
; warn_decwrap).
; A port regression test of #1328: the original gives the same value.
#c=4294967297

!TestCase{whole_wrap_const}
  r.l=#c
  !CheckEq{r,1,"r_wrapped"}
!EndTestCase
