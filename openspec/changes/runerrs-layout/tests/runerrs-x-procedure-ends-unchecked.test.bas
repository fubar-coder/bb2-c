; probe
DEFTYPE .l

!TestCase{procedure_ends_unchecked}   ; the procedure starts checked
  Function.l pu_add{x.l}
    y.l=x+1
    RunErrsOff
    Function Return y
  End Function
  RunErrsOn
  !CheckEq{pu_add{4},5,"value"}
  !CheckEq{pu_add{5},6,"again"}
!EndTestCase
