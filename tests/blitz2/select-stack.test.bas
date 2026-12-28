; select-stack (#1441) - a Select has nothing on the stack in its bodies, so a
; body is left by Goto and Return without Pop Select, and Pop Select does
; nothing there; in front of the first Case the value is on the stack, also
; for a label.  a7 is read through d0 (PutReg a7 would give a7-60) and put
; back, so a wrong one does not disturb the next check.
DEFTYPE .l

Macro spin
  MOVE.l a7,d0:PutReg d0,sp0
End Macro
Macro spout                            ; the difference is in sd
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  sd=sp1-sp0
End Macro
Macro here                             ; a7 against sp0 into `1
  MOVE.l a7,d0:PutReg d0,sp1
  `1=sp1-sp0
End Macro

!TestBatchInit
  vb.b=5:vw.w=5:vl=5:vq.q=5:vf.f=5:one=1:s$="five"
!EndTestBatchInit

Macro bodies                           ; value, matching Case; s1 to s3
  !spin
  Select `1
    Case `2:!here{s1}
  End Select
  Select `1
    Case 99:s2=0
    Case one*`2
      Select `1
        Case one*`2:!here{s2}
      End Select
  End Select
  Select `1
    Case 99:s3=0
    Default
      Select `1
        Default:!here{s3}
      End Select
  End Select
End Macro

!TestCase{number_bodies}
  !bodies{vb,5}
  !CheckEq{s1,0,"byte_case"}
  !CheckEq{s2,0,"byte_nested"}
  !CheckEq{s3,0,"byte_default"}
  !bodies{vw,5}
  !CheckEq{s1,0,"word_case"}
  !CheckEq{s2,0,"word_nested"}
  !CheckEq{s3,0,"word_default"}
  !bodies{vl,5}
  !CheckEq{s1,0,"long_case"}
  !CheckEq{s2,0,"long_nested"}
  !CheckEq{s3,0,"long_default"}
  !bodies{vq,5}
  !CheckEq{s1,0,"quick_case"}
  !CheckEq{s2,0,"quick_nested"}
  !CheckEq{s3,0,"quick_default"}
  !bodies{vf,5}
  !CheckEq{s1,0,"float_case"}
  !CheckEq{s2,0,"float_nested"}
  !CheckEq{s3,0,"float_default"}
  !bodies{vq*one,5}
  !CheckEq{s1,0,"wide_case"}
  !CheckEq{s2,0,"wide_nested"}
  !CheckEq{s3,0,"wide_default"}
!EndTestCase

!TestCase{string_bodies}
  !spin
  Select s$
    Case "five":!here{s1}
  End Select
  Select s$
    Case "six":s2=0
    Case s$
      Select s$
        Case "six":s2=0
        Default:!here{s2}
      End Select
      !here{s3}
  End Select
  !CheckEq{s1,0,"case"}
  !CheckEq{s2,0,"nested"}
  !CheckEq{s3,0,"behind_nested"}
!EndTestCase

!TestCase{goto_loop}                   ; out of a body, 1000 times
  n=0
  Select s$:Case "x":n=1:End Select    ; what the first one allocates stays
  LEA -8000(a7),a7
  m0=AvailMem_(0)
  !spin
  For i=1 To 1000
    Select s$
      Case "x":n+1
      Case s$:Goto gl_1
    End Select
    n+1
.gl_1
  Next
  !here{s1}
  For i=1 To 1000
    Select s$
      Case "x":n+1
      Default:Goto gl_2
    End Select
    n+1
.gl_2
  Next
  !here{s2}
  For i=1 To 1000
    Select vl
      Case 5
        Select s$
          Case "five":Goto gl_3
        End Select
    End Select
    n+1
.gl_3
  Next
  !spout
  m1=AvailMem_(0)
  LEA 8000(a7),a7
  !CheckEq{n,0,"bodies"}
  !CheckEq{s1,0,"case"}
  !CheckEq{s2,0,"default"}
  !CheckEq{sd,0,"nested"}
  !Check{m0-m1<4000,"memory"}
!EndTestCase

!TestCase{goto_types}                  ; each type once
  sd=0:v=0
  Macro away                           ; value, label
    Select `1
      Case one:v+100
      Case 5:Goto `2
    End Select
    v+100
.`2
    v+1
  End Macro
  !spin
  !away{vb,gt_1}
  !away{vw,gt_2}
  !away{vl,gt_3}
  !away{vq,gt_4}
  !away{vf,gt_5}
  !away{vq*one,gt_6}
  !spout
  !CheckEq{v,6,"bodies"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{for_and_select}              ; the loop alone needs Pop For
  n=9
  !spin
  For i=1 To n
    Select i
      Case 1:v=1
      Case 2:Pop For:Goto fs_out
    End Select
  Next
.fs_out
  !spout
  !CheckEq{i,2,"counter"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{return_number}               ; Return in a body
  Goto rn_go
.rn_sub
  Select n
    Case 1:r=1:Return
    Case 2:r=2:Pop Select:Return
    Default
      Select vq*one
        Case 5:r=3:Return
      End Select
  End Select
  r=9
  Return
.rn_go
  t=0
  !spin
  For n=1 To 3
    Gosub rn_sub
    t=t*10+r
  Next
  !spout
  !CheckEq{t,123,"bodies"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{return_string}
  Goto rs_go
.rs_sub
  Select Mid$("abc",n,1)
    Case "a":r=1:Return
    Case "b":r=2:Pop Select:Return
    Default:r=3:Return
  End Select
  r=9
  Return
.rs_go
  t=0
  !spin
  For n=1 To 3
    Gosub rs_sub
    t=t*10+r
  Next
  !spout
  !CheckEq{t,123,"bodies"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{pop_goes_on}                 ; Pop Select in a body that goes on
  v=0
  !spin
  Select vl
    Case 5:Pop Select:v+1
    Case 6:v+100
  End Select
  Select s$
    Case "five":Pop Select:v+1
    Default:v+100
  End Select
  !spout
  !CheckEq{v,2,"bodies"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

!TestCase{before_first}                ; the value is there from the first statement on
  t=0:k=0
  !spin
  Select vl

    ; a comment
    #ss_const=3
    CNIF 1=1
    CEND
.bf_again
    k+1
    If k<#ss_const Then Goto bf_again
    Case 5:t+1:!here{s1}
    Default:t+100
  End Select
  Select vq*one
.bf_wide
    Case 5:t+10
    Default:t+100
  End Select
  Select vw
    k=k+1
    Default:t+1000:!here{s2}
  End Select
  Select vb
    k=k+1
  End Select
  Select s$
  End Select
  !spout
  !CheckEq{k,5,"passes"}
  !CheckEq{t,1011,"bodies"}
  !CheckEq{s1,0,"case"}
  !CheckEq{s2,0,"default"}
  !CheckEq{sd,0,"stack"}
!EndTestCase

Macro ss_cases
  Case `1:t+1
  Case `2:t+20
End Macro
Macro ss_code
  k+`1:k+`1
End Macro

!TestCase{directives}                  ; between Select and the first Case
  t=0:k=0
  !spin
  Select vl
    !ss_cases{4,5}
  End Select
  Select vl:!ss_code{1}:!ss_cases{4,5}
  End Select
  Select vl
    !ss_code{2}
    CNIF 1=2
      Case 5:t+5000
    CELSE
      Case 4:t+7000
    CEND
    Case 5:t+4000
  End Select
  !spout
  !CheckEq{k,6,"code"}
  !CheckEq{t,4040,"bodies"}
  !CheckEq{sd,0,"stack"}
!EndTestCase
