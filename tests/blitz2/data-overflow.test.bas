; data-overflow (#1305) - a Data value with a point whose Float is beyond
; the Long range, under a whole or a Quick type (Data.b, Data.w, Data.l,
; Data.q; spec compiler/expression-types, "A constant evaluation keeps its
; values and errors"): the data sources of data-overflow.test/ each have
; one such value (5000000000000000000.0, -5000000000000000000.0,
; 2147483648.0, 2147483647.0 whose Float is 2^31) or a boundary that stays
; "Bad Data" (3.0 and 3.5 under Data.l, 70000.0 under Data.w).  The port
; gave "Bad Data" for each; blitz2 1.95 and the CD's blitz2 2.10 give
; "Numeric Over Flow" for the values beyond the Long range (their reading
; of a number with a point refuses a whole part from 8388608 on, #1239)
; and "Bad Data" for the boundaries.  A value with an exponent:
; data-overflow-exp.
; Correct: each compile of a value beyond the Long range stops with
; "Numeric Over Flow" at the line of the value, as a constant evaluation
; (#1300); the boundaries stay "Bad Data" (asserted in
; data-overflow.test.toml); whole Data.l values at the ends of the Long
; range are read.
.d
  Data.l 2147483647,-2147483648
!TestCase{in_range}
  Restore d
  Read l.l,m.l
  !CheckEq{l,2147483647,"largest long"}
  !CheckEq{m,-2147483648,"smallest long"}
!EndTestCase
