; const-eval-overflow (#1300) - a constant evaluation (a # constant, a CNIF
; condition, an operand of the inline assembler, Dcb, a ~ constant, the
; size of a NewType field; spec compiler/expression-types, "A constant
; evaluation keeps its values and errors") whose value is a Float beyond
; the Long range: the data sources of const-eval-overflow.test/ each have
; one such value (5000000000000000000.0, 2147483648.0, 4294967296.0, 1E10,
; 3E9).  The port took it wrapped or as 0 (#c=5000000000000000000.0 and
; #c=4294967296.0 0, #c=1E10 1410065408); the size of a NewType field was
; "Fractions Not allowed in Constants".  A whole value with a point inside
; the Long range whose Float is 2^31 (2147483646.0) is taken by its
; written value (#1325): const-point-whole-value.  blitz2 1.95 and the CD's blitz2 2.10 give
; "Numeric Over Flow" for a literal with a point whose whole part is
; 8388608 or more and "Illegal Constant Expression" for 4294967296.0, 1E10
; and 3E9 (they refuse every Float there; their reading wrapped
; 4294967296.0 to 0.0).
; Correct: each compile stops with "Numeric Over Flow" at the line of the
; value (asserted in const-eval-overflow.test.toml), but a lone literal
; with a point whose written value is whole and up to 2^47-1 (2147483648.0,
; 4294967296.0, 3E9, 1E10) keeps the low 32 bits of that value with the
; warning decwrap (#1328: its children compile; the values are checked by
; compiler-lone-decimal-beyond-long); a Float up to the
; largest one below 2^31 and whole arithmetic beyond the Long range (its
; low 32 bits, as in the originals, with the warning decwrap: #1321) are
; taken.
#c1=2147483520.0
#c2=1E9
#c3=2147483647+1
!TestCase{in_range}
  !CheckEq{#c1,2147483520,"largest Float below 2^31"}
  !CheckEq{#c2,1000000000,"exponent"}
  !CheckEq{#c3,-2147483648,"whole sum wraps"}
!EndTestCase
