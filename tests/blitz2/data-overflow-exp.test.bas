; data-overflow-exp (#1305) - a Data value with an exponent whose Float is
; beyond the Long range under a whole or a Quick type: the data sources
; l-exp (Data.l 1E10) and q-exp (Data.q 1E10) of data-overflow-exp.test/;
; the boundary l-neg2e31 (Data.l -2147483648.0, whose Float is in the Long
; range) stays "Bad Data", as every other Float value under Data.l.  The
; port gave "Bad Data" for each; blitz2 1.95 and the CD's blitz2 2.10 give
; "Bad Data" for 1E10 and "Numeric Over Flow" for -2147483648.0 (their
; reading of a number with a point, #1239), so only the port is judged.
; Correct: "Numeric Over Flow" at the line of 1E10, as a constant
; evaluation (#1300), and "Bad Data" for -2147483648.0 (asserted in
; data-overflow-exp.test.toml); a Data.f value of 1E10 is read.
.d
  Data.f 1E10
!TestCase{float_data}
  Restore d
  Read f.f
  !CheckEq{f,1E10,"Data.f 1E10"}
!EndTestCase
