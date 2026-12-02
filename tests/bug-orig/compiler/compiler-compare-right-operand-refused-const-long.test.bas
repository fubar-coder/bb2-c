; compiler-compare-right-operand-refused-const-long (#1182) - a Float
; constant as left operand of a bit operator whose right operand is a
; comparison, under a Long destination.
; BUG(orig) (#1182): the comparison's boolean is a Word, and the left
; operand is converted down to Word before the operation: 0.1 is a Float
; constant (not exact in 16.16), and rl.l=0.1 OR (l1<>l1) computes 0 OR 0
; and gives 0; the original compiles it only because of this conversion.
; Correct: a Float constant is refused as a Float variable is, as in
; rb.b=w AND 30000.3: a Float has no AND, OR, EOR or shift, so the
; expression is refused with "Illegal Operator for Type" (spec
; compiler/expression-types, "A constant with a point that is a Float").
!TestCase{compare_right_float_constant_long}
  l1.l=3 : rl.l=0
  rl=0.1 OR (l1<>l1)
  !CheckEq{rl,0,"rl_or_compare"}
!EndTestCase
