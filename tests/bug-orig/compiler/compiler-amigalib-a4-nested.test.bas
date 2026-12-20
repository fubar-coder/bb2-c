; compiler-amigalib-a4-nested (#958) - an AmigaOS call with parameters in
; a4 and d0 whose arguments are calls of a Function that changes a shared
; variable.  The library is tests/bug-orig/amiga/a4d0lib.c:
; TestCallA4D0(a,b) takes a in a4 and b in d0 and is only an RTS, so its
; result is b; TestCallA4D0A4(a,b) returns a.  TestCallD0A4(a,b) and
; TestCallD0A4D0(a,b) take a in d0 and b in a4 and return b and a.
; CalcNextValue returns the old NextValue and doubles it: the first
; argument is 1, the second 2.  In the Statements the values also come from
; local variables, which are read again after the call; a4 is put back
; before their end (GetReg), so that the UNLK is right with the changed a4.
; Correct: the arguments are worked out in their order, each before a4 is
; loaded (results 2 and 1 for either order of the registers, NextValue 4),
; and a4 is the same before and after the call.
DEFTYPE .l

Function CalcNextValue{}
  Shared NextValue
  old=NextValue
  NextValue=NextValue LSL 1
  Function Return old
End Function

Statement calllocal2{}
  Shared before,after,res,seen,NextValue
  l=100:NextValue=1
  PutReg a4,before
  res=l+TestCallD0A4(l+CalcNextValue{},l+CalcNextValue{})
  PutReg a4,after
  seen=l
  GetReg a4,before
End Statement

Statement calllocal{}
  Shared before,after,res,seen,NextValue
  l=100:NextValue=1
  PutReg a4,before
  res=l+TestCallA4D0(l+CalcNextValue{},l+CalcNextValue{})
  PutReg a4,after
  seen=l
  GetReg a4,before
End Statement

!TestCase{shared_value}
  NextValue=1
  r=TestCallA4D0(CalcNextValue{},CalcNextValue{})
  !CheckEq{r,2,"d0"}
  !CheckEq{NextValue,4,"next_value"}
  NextValue=1
  r=TestCallA4D0A4(CalcNextValue{},CalcNextValue{})
  !CheckEq{r,1,"a4"}
!EndTestCase

!TestCase{shared_value_d0a4}
  NextValue=1
  r=TestCallD0A4(CalcNextValue{},CalcNextValue{})
  !CheckEq{r,2,"a4"}
  !CheckEq{NextValue,4,"next_value"}
  NextValue=1
  r=TestCallD0A4D0(CalcNextValue{},CalcNextValue{})
  !CheckEq{r,1,"d0"}
  !CheckEq{NextValue,4,"next_value_2"}
!EndTestCase

!TestCase{call_in_argument}
  NextValue=1
  r=TestCallA4D0(CalcNextValue{},TestCallA4D0(CalcNextValue{},CalcNextValue{}))
  !CheckEq{r,4,"d0"}
  !CheckEq{NextValue,8,"next_value"}
!EndTestCase

!TestCase{local_values}
  before=0:after=0:res=0:seen=0
  calllocal{}
  !CheckEq{NextValue,4,"next_value"}
  !CheckEq{seen,100,"local"}
  !CheckEq{res,202,"result"}
  !Check{after=before,"a4_kept"}
!EndTestCase

!TestCase{local_values_d0a4}
  before=0:after=0:res=0:seen=0
  calllocal2{}
  !CheckEq{NextValue,4,"next_value"}
  !CheckEq{seen,100,"local"}
  !CheckEq{res,202,"result"}
  !Check{after=before,"a4_kept"}
!EndTestCase
