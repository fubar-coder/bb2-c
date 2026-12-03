; literal-q48-const-bitop (#1250) - a constant with a point of 32768 and
; more beside a Quick under a bit operator is no 48.16 constant: it stays
; a Float, which AND refuses (spec compiler/expression-types, "A constant
; with a point beyond the Quick range beside a Quick is a 48.16
; constant", scenario "Not under a bit operator"); the original refuses
; it alike.
; Correct: "Illegal Operator for Type" at its line; nothing runs.
!TestCase{bit_operator}
  q.q=1.5
  r.l=q AND 40000.5
!EndTestCase
