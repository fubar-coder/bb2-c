; const-eval-neg-fraction (#1319) - a constant evaluation (spec
; compiler/expression-types, "A constant evaluation keeps its values and
; errors") of a negated constant with a point: its value is whole by the
; value written, not by its Float.  The data sources of
; const-eval-neg-fraction.test/ each have one constant whose Float is
; whole but whose value is not: -2147483648.5, -2147483648.00002 and
; -2147483647.5 (their Float is -2^31), -100000000.5 (its Float
; -100000000), and the positive forms 100000000.5 and 2147483648.5 (its
; Float 2^31, beyond the Long range).  The port took the negated ones as
; their Float's whole value (-2147483648 and -100000000) while it refused
; the positive ones.  blitz2 1.95 and 2.10 refuse each of them.
; Correct: each negated one and 100000000.5 stop the compile with
; "Illegal Constant Expression", 2147483648.5 with "Numeric Over Flow" (a
; Float beyond the Long range, #1300), at the line of the value (asserted
; in const-eval-neg-fraction.test.toml); a negated whole value with a
; point is taken (#1296).
#n1=-2147483648.0
#n2=-2147483520.0
#n3=-100000000.0
!TestCase{negated_whole}
  !CheckEq{#n1,-2147483648,"n1"}
  !CheckEq{#n2,-2147483520,"n2"}
  !CheckEq{#n3,-100000000,"n3"}
!EndTestCase
