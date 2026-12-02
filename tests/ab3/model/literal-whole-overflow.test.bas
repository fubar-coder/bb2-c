; literal-whole-overflow - in AB3 mode a whole number beyond the Long range
; is refused ("Numeric Over Flow" at its line), as in BB2 mode: the reading of the
; digits (fetchdec) decides on it after the last digit; a number with a
; point or an exponent is read up to the range of a Float (#1239;
; spec compiler/expression-types, "A number without a point or an
; exponent").
; Correct: the compile ends with the error, nothing runs.
!TestCase{whole_overflow}
  r.l=99999999999
!EndTestCase
