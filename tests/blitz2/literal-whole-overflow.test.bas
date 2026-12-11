; literal-whole-overflow - a whole number beyond the Long range up to
; 2^47-1 is read as the decimal calculation of its value (#1328; spec
; compiler/expression-types, "A lone decimal whole literal beyond the Long
; range is read as its decimal calculation", scenario "A number without a
; point or an exponent"): under a Long destination its low 32 bits, with
; the warning decwrap (the compiler-cli case warn_decwrap).  The original
; refuses it ("Numeric Over Flow" at its line: the reading of its digits,
; fetchdec, overflows a shift), as the port did from #1248 to #1328; a
; whole number beyond 2^47-1 stays refused (literal-whole-beyond-48).
; Correct: r is 1215752191, the low 32 bits of 99999999999.
!TestCase{whole_overflow}
  r.l=99999999999
  !CheckEq{r,1215752191,"low_bits"}
!EndTestCase
