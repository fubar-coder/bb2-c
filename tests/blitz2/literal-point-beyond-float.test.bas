; literal-point-beyond-float - a number with a point above the largest
; Float is refused ("Numeric Over Flow" at its line; spec
; compiler/expression-types, "The largest Float and beyond", #1239); the
; original refuses it too, as it refuses every whole part from 8388608.
; Correct: the compile ends with the error, nothing runs.
!TestCase{beyond_float}
  rf.f=10000000000000000000.0
!EndTestCase
