; probe
DEFTYPE .l

!TestCase{procedure_ends_checked}     ; the procedure starts unchecked
  RunErrsOff
  Function.l pe_add{x.l}
    y.l=x+1
    RunErrsOn
    Function Return y
  End Function
  !CheckEq{pe_add{4},5,"value"}
!EndTestCase
