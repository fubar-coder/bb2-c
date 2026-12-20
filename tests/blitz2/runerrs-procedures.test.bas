; runerrs-procedures (#1438) - a Function or Statement that starts on one
; side of RunErrsOff and RunErrsOn and ends on the other; the procedures
; around them keep their debugger records (TRAP #4, two longs, TRAP #5).
DEFTYPE .l

!TestCase{ends_checked}
  RunErrsOff
  Function.l pe_add{x.l}
    y.l=x+1
    RunErrsOn
    Function Return y
  End Function
  !CheckEq{pe_add{4},5,"value"}
!EndTestCase

!TestCase{ends_checked_between}       ; behind and in front of a checked one
  Function.l pb_one{x.l}
    y.l=x*2
    Function Return y
  End Function
  RunErrsOff
  Function.l pb_two{x.l}
    y.l=x*3
    RunErrsOn
    Function Return y
  End Function
  Function.l pb_three{x.l}
    y.l=x*5
    Function Return y
  End Function
  !CheckEq{pb_one{7},14,"before"}
  !CheckEq{pb_two{7},21,"mixed"}
  !CheckEq{pb_three{7},35,"behind"}
!EndTestCase

!TestCase{ends_unchecked}
  Function.l pu_add{x.l}
    y.l=x+1
    RunErrsOff
    Function Return y
  End Function
  RunErrsOn
  !CheckEq{pu_add{4},5,"value"}
  !CheckEq{pu_add{5},6,"again"}
!EndTestCase

!TestCase{checks_from_unchecked}      ; the checks compiled into a procedure
  Statement pc_set{n.l}
    Dim pa(3)
    pa(n)=1
  End Statement
  RunErrsOff
  pc_set{3}
  !ExpectError{"Array Subscript out of Range"}
  pc_set{9}
  RunErrsOn
!EndTestCase
