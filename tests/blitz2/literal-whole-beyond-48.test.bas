; literal-whole-beyond-48 (#1248) - a whole literal of 2^47 and more is
; beyond the 48.16 range: refused also beside a Quick (spec
; compiler/expression-types, "A lone decimal whole literal beyond the Long
; range is read as its decimal calculation", scenario "Beyond 48 bits");
; the original refuses it too (a shift of its reader overflows).
; Correct: "Numeric Over Flow" at the line of the literal; nothing runs.
!TestCase{beyond_48}
  q.q=1
  x.q=q+140737488355328
!EndTestCase
