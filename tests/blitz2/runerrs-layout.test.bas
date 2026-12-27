; runerrs-layout (#1438) - RunErrsOff and RunErrsOn switch checks, not the
; layout: Data and its Read, For and its Next or Pop For, Select and its
; End Select or Pop Select fit together across the directives.  Every loop
; and Select case measures a7 and puts it back, as in runerrs-calls.
DEFTYPE .l

!TestCase{read_unchecked}             ; Data checked, Read not
  Restore ru_data
  RunErrsOff
  Read b.b,w.w,l,q.q,f.f,s$,e.w
  RunErrsOn
  !CheckEq{b,5,"byte"}
  !CheckEq{w,456,"word"}
  !CheckEq{l,70000,"long"}
  !CheckQEq{q,1.5,"quick"}
  !CheckFltNear{f,2.5,0.01,"float"}
  !CheckStrEq{s$,"abc","string"}
  !CheckEq{e,99,"after"}
  Goto ru_end
.ru_data
  Data.b 5
  Data.w 456
  Data.l 70000
  Data.q 1.5
  Data.f 2.5
  Data$ "abc"
  Data.w 99
.ru_end
!EndTestCase

!TestCase{data_unchecked}             ; Read checked, Data not
  Restore du_data
  Read w.w,x.w,s$,l
  !CheckEq{w,123,"first"}
  !CheckEq{x,456,"second"}
  !CheckStrEq{s$,"abc","string"}
  !CheckEq{l,70000,"long"}
  Goto du_end
  RunErrsOff
.du_data
  Data.w 123,456
  Data$ "abc"
  Data.l 70000
  RunErrsOn
.du_end
!EndTestCase

!TestCase{restore_mixed}              ; one Read for blocks of both kinds
  t=0
  For k=1 To 2
    If k=1 Then Restore rm_on Else Restore rm_off
    RunErrsOff
    Read w.w
    RunErrsOn
    t+w
    Read w
    t+w
  Next
  !CheckEq{t,1111,"sum"}
  Goto rm_end
.rm_on
  Data.w 1,10
  RunErrsOff
.rm_off
  Data.w 100,1000
  RunErrsOn
.rm_end
!EndTestCase

!TestCase{mismatch}                   ; the type word of an unchecked Data
  Restore mm_data
  RunErrsOff
  Read w.w
  RunErrsOn
  !ExpectError{"Data type mismatch"}
  Read l
  RunErrsOff
.mm_data
  Data.w 1,2
  RunErrsOn
!EndTestCase

!TestCase{for_checked}                ; Next unchecked: word and long
  n=0
  MOVE.l a7,d0:PutReg d0,sp0
  For i.w=1 To 3
    n+1
    RunErrsOff
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,3,"word_count"}
  !CheckEq{sp1-sp0,0,"word_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  For j.l=1 To 3
    n+1
    RunErrsOff
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,6,"long_count"}
  !CheckEq{sp1-sp0,0,"long_stack"}
!EndTestCase

!TestCase{for_unchecked}              ; Next checked
  n=0
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  For i.w=1 To 3
    n+1
    RunErrsOn
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,3,"count"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for_unchecked}
  MOVE.l a7,d0:PutReg d0,sp0
  For i.w=1 To 3
    RunErrsOff
    If i=2 Then Pop For:Goto pf_out
    RunErrsOn
  Next
.pf_out
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{i,2,"index"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{select_checked}             ; End Select unchecked: word, long, string, 48.16
  r=0:w.w=2:l=70000:s$="two":q.q=1.5:one=1
  MOVE.l a7,d0:PutReg d0,sp0
  Select w
    Case 1:r=1
    RunErrsOff
    Case 2:r=2
  End Select
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,2,"word"}
  !CheckEq{sp1-sp0,0,"word_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  Select l
    RunErrsOff
    Case 70000:r=3
  End Select
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,3,"long"}
  !CheckEq{sp1-sp0,0,"long_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  Select s$
    RunErrsOff
    Case "two":r=4
  End Select
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,4,"string"}
  !CheckEq{sp1-sp0,0,"string_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  Select q*one
    RunErrsOff
    Case 1.5:r=5
    Default:r=9
  End Select
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,5,"wide"}
  !CheckEq{sp1-sp0,0,"wide_stack"}
!EndTestCase

!TestCase{select_unchecked}           ; Case and End Select checked
  r=0:w.w=2
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Select w
    RunErrsOn
    Case 1:r=1
    Case 2:r=2
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,2,"value"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_select_unchecked}
  w.w=2
  MOVE.l a7,d0:PutReg d0,sp0
  Select w
    Case 2
      RunErrsOff
      Pop Select:Goto ps_out
      RunErrsOn
  End Select
.ps_out
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{for_types}                  ; byte, quick and float, both ways
  n=0
  MOVE.l a7,d0:PutReg d0,sp0
  For fb.b=1 To 3
    n+1
    RunErrsOff
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,3,"b_checked"}
  !CheckEq{sp1-sp0,0,"b_checked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  For fb=1 To 3
    n+1
    RunErrsOn
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,6,"b_unchecked"}
  !CheckEq{sp1-sp0,0,"b_unchecked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  For fq.q=1 To 3
    n+1
    RunErrsOff
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,9,"q_checked"}
  !CheckEq{sp1-sp0,0,"q_checked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  For fq=1 To 3
    n+1
    RunErrsOn
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,12,"q_unchecked"}
  !CheckEq{sp1-sp0,0,"q_unchecked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  For ff.f=1 To 3
    n+1
    RunErrsOff
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,15,"f_checked"}
  !CheckEq{sp1-sp0,0,"f_checked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  For ff=1 To 3
    n+1
    RunErrsOn
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,18,"f_unchecked"}
  !CheckEq{sp1-sp0,0,"f_unchecked_stack"}
!EndTestCase

!TestCase{for_nested}                 ; an unchecked loop in a checked one
  n=0
  MOVE.l a7,d0:PutReg d0,sp0
  For i.w=1 To 3
    RunErrsOff
    For j=1 To 2
      n+1
    Next
    RunErrsOn
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,6,"count"}
  !CheckEq{sp1-sp0,0,"count_stack"}
!EndTestCase

!TestCase{select_unchecked_types}     ; Case, Default and End Select checked
  r=0:s$="two":q.q=1.5:one=1
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Select s$
    RunErrsOn
    Case "one":r=1
    Case "two":r=2
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,2,"string"}
  !CheckEq{sp1-sp0,0,"string_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Select q*one
    RunErrsOn
    Case 1:r=1
    Case 1.5:r=3
    Default:r=9
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,3,"wide"}
  !CheckEq{sp1-sp0,0,"wide_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  Select q*one
    Case 1:r=1
    RunErrsOn
    Default:r=4
  End Select
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,4,"default"}
  !CheckEq{sp1-sp0,0,"default_stack"}
!EndTestCase

!TestCase{for_dynamic}                ; end and step as variables, downwards
  n=0:e=1:s=-1
  MOVE.l a7,d0:PutReg d0,sp0
  For j=3 To e Step s
    n+1
    RunErrsOff
    If n=9 Then Pop For:Goto fd_out
  Next
  RunErrsOn
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,3,"checked"}
  !CheckEq{sp1-sp0,0,"checked_stack"}
  MOVE.l a7,d0:PutReg d0,sp0
  RunErrsOff
  For i.w=3 To e Step s
    RunErrsOn
    n+1
    If n=5 Then Pop For:Goto fd_out
  Next
.fd_out
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{n,5,"unchecked"}
  !CheckEq{sp1-sp0,0,"unchecked_stack"}
!EndTestCase
