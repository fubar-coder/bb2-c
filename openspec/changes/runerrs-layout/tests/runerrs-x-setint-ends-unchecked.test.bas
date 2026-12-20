; probe
DEFTYPE .l

!TestCase{setint_ends_unchecked}
  ticks=0
  SetInt 5
    ticks+1
    RunErrsOff
  End SetInt
  RunErrsOn
  VWait 10
  ClrInt 5
  !Check{ticks>0,"ran"}
!EndTestCase
