; compiler-whole-literal-wrap (#1248, #1328) - a whole number of 2^32 and
; more: r.l=4294967296 is 0, the low 32 bits of its written value, as in
; the original (its reader, fetchdec, checks the shifts of its Long but
; not its adds, so the literal wraps silently).  #1248 refused it
; ("Numeric Over Flow"); since #1328 a whole literal up to 2^47-1 is read
; as the decimal calculation of its value: under a Long destination its
; low 32 bits with the warning decwrap (spec compiler/expression-types, "A
; lone decimal whole literal beyond the Long range is read as its decimal
; calculation"; the warning: compiler-cli warn_decwrap).
; A port regression test of #1328: the original gives the same value.
!TestCase{whole_wrap}
  r.l=4294967296
  !CheckEq{r,0,"r_wrapped"}
!EndTestCase
