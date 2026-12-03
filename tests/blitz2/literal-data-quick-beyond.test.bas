; literal-data-quick-beyond (#1250) - a Data.q value with a point of
; 32768 and more is "Bad Data", as in the original (spec
; compiler/expression-types, "A Data.q value with a point is read in the
; Quick range"); the port took 32768.0 as $7FFFFFFF since #1070.
; Correct: "Bad Data" at the Data line; nothing runs.
.quick_data
  Data.q 32768.0

!TestCase{data_beyond}
  Restore quick_data
  Read q.q
!EndTestCase
