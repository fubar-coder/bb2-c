; const-shift-q48-value (#1364) - a constant shift of Quick class whose
; 48.16 value is beyond -(2^47-1) to 2^47-1 (0.5 LSL 48, 2^47: the 48.16
; value wraps to -2^63, which the pass holds no exact value of) used as a
; value: the data sources of const-shift-q48-value.test/ take it under a
; Long, Quick and Float destination, in NPrint and as an operand of +.  The
; port refused each with "Illegal Operator for Type" (p5constapply); the
; user's decision of 2026-12-10 ("#1350 warnings; 0.5 LSL 48 as a value"):
; "Numeric Over Flow" at its line, as a decimal calculation beyond that
; range (spec compiler/expression-types, "A shift count is a whole
; number", the scenario "A constant shift beyond the 48.16 range as a
; value").  As a bit operand or a count it stays 0 (#1350).
; Correct: each compile stops with "Numeric Over Flow" at the line of the
; shift (asserted in const-shift-q48-value.test.toml); the case below
; compiles its neighbours: 0.5 LSL 47 (2^46) as a value, 0.5 LSL 48 as a
; bit operand and as a count.
!TestCase{neighbours}
  l.l=-1 : m.l=-1
  f.f=0.5 LSL 47
  g.f=f/65536/65536
  !CheckEq{g,16384,"value_2e46"}
  r.l=l AND (0.5 LSL 48)
  !CheckEq{r,0,"bit_operand"}
  r=m LSR (0.5 LSL 48)
  !CheckEq{r,-1,"count"}
!EndTestCase
