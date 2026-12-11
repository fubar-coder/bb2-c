; compiler-whole-literal-wrap-byte (#1248, #1328) - a whole number of 2^32
; and more whose low 32 bits are a Byte: b.b=4294967301 is 5, as in the
; original (the add of its reader carries and the value wraps).  #1248
; refused it ("Numeric Over Flow"); since #1328 its low 32 bits with the
; warning decwrap (compiler-cli warn_decwrap).
; A port regression test of #1328: the original gives the same value.
!TestCase{whole_wrap_byte}
  b.b=4294967301
  !CheckEq{b,5,"b_wrapped"}
!EndTestCase
