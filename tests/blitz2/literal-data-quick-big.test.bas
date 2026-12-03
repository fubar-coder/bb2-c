; literal-data-quick-big (#1250) - a Data.q value with a point beyond the
; Quick range stays "Bad Data", as in the original (spec
; compiler/expression-types, "A Data.q value with a point is read in the
; Quick range").
; Correct: "Bad Data" at the Data line; nothing runs.
.quick_data
  Data.q 40000.5

!TestCase{data_big}
  Restore quick_data
  Read q.q
!EndTestCase
