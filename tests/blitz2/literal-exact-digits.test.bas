; literal-exact-digits (#1250) - whether a constant with a point is exact
; in 16.16 is judged on all its digits: 0.0000152587890625 (1/65536,
; 16 fraction digits) is exact, a Quick also beside a whole operand (spec
; compiler/expression-types, "Only the Float reading of a constant takes
; its FFP value", scenario "Exact by its digits").  The port judged a
; literal of more than 12 fraction digits not exact (a Float): AND
; refused it.  The original refuses the literal ("Numeric Over Flow",
; #1239's limit of the fraction).
; Correct: w AND 0.0000152587890625 takes the whole part 0; the division
; is a 48.16 one (3 / (1/65536) = 196608).
!TestCase{exact_by_its_digits}
  w.w=5
  r.l=w AND 0.0000152587890625
  !CheckEq{r,0,"and_whole_part"}
  l.l=3
  r=l/0.0000152587890625
  !CheckEq{r,196608,"division_q48"}
!EndTestCase
