; literal-data-quick-below (#1250) - a Data.q value with a point below
; -32768 by its written value is "Bad Data", as in the original (spec
; compiler/expression-types, "A Data.q value with a point is read in the
; Quick range"); the port took -32768.00001 as $80000000 since #1070.
; Correct: "Bad Data" at the Data line; nothing runs.
.quick_data
  Data.q -32768.00001

!TestCase{data_below}
  Restore quick_data
  Read q.q
!EndTestCase
