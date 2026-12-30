; seterr-blocks (OpenSpec change seterr-scope, #1466) - the handler of a
; SetErr inside a block ends with the block: While, Repeat, If, each branch
; of an If and of a Select, and the part of a Select in front of its first
; Case.  Pop While, Pop Repeat, Pop If and Pop Select end it too.  (For:
; compiler-seterr-for-ended; an error without another handler:
; seterr-blocks-reported.)
; Correct: handler A of the case takes the error behind the block, with its
; own stack.  The original has one handler for the whole program, that of
; the ended block.
DEFTYPE .l
.sb_boom
  Dc.b "Boom",0
  Even
Macro boom                            ; a runtime error, deep in the stack
  LEA -16(a7),a7:MOVE.l #sb_boom,d0:TRAP #0
End Macro
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro outer                           ; !outer{label}: handler A, goes on at label
  a=0:b=0:c=0:v=0:k=1
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto `1
  End SetErr
End Macro
Macro inner                           ; !inner{label}: handler B of a block
  SetErr
    b+1
    GetReg d0,sp0:MOVE.l d0,a7
    Goto `1
  End SetErr
End Macro

!TestCase{in_while}
  !outer{wh_on}
  While c<3
    c+1
    !inner{wh_on}
  Wend
  !boom
.wh_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_while_skipped}           ; no pass
  !outer{ws_on}
  While c
    !inner{ws_on}
  Wend
  !boom
.ws_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_repeat}
  !outer{re_on}
  Repeat
    c+1
    !inner{re_on}
  Until c=3
  !boom
.re_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_if}
  !outer{ib_on}
  If k
    !inner{ib_on}
  EndIf
  !boom
.ib_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_if_line}
  !outer{il_on}
  If k Then SetErr:b+1:GetReg d0,sp0:MOVE.l d0,a7:Goto il_on:End SetErr
  !boom
.il_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_branch}                  ; the branch before Else
  !outer{br_on}
  If k
    !inner{br_on}
  Else
    c+1
  EndIf
  !boom
.br_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_else}
  !outer{el_on}
  If k=0
    c+1
  Else
    !inner{el_on}
  EndIf
  !boom
.el_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_case_number}
  !outer{cn1_on}
  Select k
    Case 1
      !inner{cn1_on}
      c+1
    Case 2
      c+10
  End Select
  !boom
.cn1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_last_case_number}
  !outer{cn2_on}
  Select k
    Case 2
      c+10
    Case 1
      !inner{cn2_on}
      c+1
  End Select
  !boom
.cn2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_default_number}
  !outer{cn3_on}
  Select k
    Case 2
      c+10
    Default
      !inner{cn3_on}
      c+1
  End Select
  !boom
.cn3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_case_number}
  !outer{cn4_on}
  Select k
    !inner{cn4_on}
    Case 2
      c+10
    Case 1
      c+1
      !boom
  End Select
.cn4_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_default_number}
  !outer{cn5_on}
  Select k
    !inner{cn5_on}
    Default
      c+1
      !boom
  End Select
.cn5_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_end_number}          ; a Select without a Case
  !outer{cn6_on}
  Select k
    !inner{cn6_on}
  End Select
  !boom
.cn6_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_case_string}
  !outer{cs1_on}
  Select "abc"
    Case "abc"
      !inner{cs1_on}
      c+1
    Case "x"
      c+10
  End Select
  !boom
.cs1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_last_case_string}
  !outer{cs2_on}
  Select "abc"
    Case "x"
      c+10
    Case "abc"
      !inner{cs2_on}
      c+1
  End Select
  !boom
.cs2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_default_string}
  !outer{cs3_on}
  Select "abc"
    Case "x"
      c+10
    Default
      !inner{cs3_on}
      c+1
  End Select
  !boom
.cs3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_case_string}
  !outer{cs4_on}
  Select "abc"
    !inner{cs4_on}
    Case "x"
      c+10
    Case "abc"
      c+1
      !boom
  End Select
.cs4_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_default_string}
  !outer{cs5_on}
  Select "abc"
    !inner{cs5_on}
    Default
      c+1
      !boom
  End Select
.cs5_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_end_string}          ; a Select without a Case
  !outer{cs6_on}
  Select "abc"
    !inner{cs6_on}
  End Select
  !boom
.cs6_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{in_case_quick}
  !outer{cq1_on}
  Select k*1.5
    Case 1.5
      !inner{cq1_on}
      c+1
    Case 2
      c+10
  End Select
  !boom
.cq1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_last_case_quick}
  !outer{cq2_on}
  Select k*1.5
    Case 2
      c+10
    Case 1.5
      !inner{cq2_on}
      c+1
  End Select
  !boom
.cq2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{in_default_quick}
  !outer{cq3_on}
  Select k*1.5
    Case 2
      c+10
    Default
      !inner{cq3_on}
      c+1
  End Select
  !boom
.cq3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_case_quick}
  !outer{cq4_on}
  Select k*1.5
    !inner{cq4_on}
    Case 2
      c+10
    Case 1.5
      c+1
      !boom
  End Select
.cq4_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_default_quick}
  !outer{cq5_on}
  Select k*1.5
    !inner{cq5_on}
    Default
      c+1
      !boom
  End Select
.cq5_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"body"}
!EndTestCase

!TestCase{before_end_quick}           ; a Select without a Case
  !outer{cq6_on}
  Select k*1.5
    !inner{cq6_on}
  End Select
  !boom
.cq6_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{nested_blocks}              ; the handler of the block around it
  a=0:b=0:v=0:k=1
  If k
    !sp{sp0}
    SetErr
      !sp{v}
      a+1
      Goto nb_on
    End SetErr
    While b=0
      !inner{nb_on}
      k=2
      If k=2 Then Pop While:Goto nb_out
    Wend
.nb_out
    Repeat
      !inner{nb_on}
    Until k=2
    !boom
  EndIf
.nb_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{siblings}                   ; two blocks at the same depth
  !outer{si_on}
  If k
    !inner{si_on}
  EndIf
  If k
    !boom
  EndIf
.si_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{sibling_branches}
  !outer{sb_on}
  For i=1 To 2
    If i=1
      !inner{sb_on}
    Else
      !boom
    EndIf
  Next
.sb_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{next_pass}                  ; the handler of the first pass
  !outer{nx_on}
  Repeat
    c+1
    If c=2 Then Goto nx_skip
    !inner{nx_on}
.nx_skip
    If c=2 Then !boom
  Until c=3
.nx_on
  ClrErr
  !CheckEq{a,0,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
!EndTestCase

!TestCase{passes_1000}                ; the same SetErr in 1000 passes
  !outer{ps_on}
  While c<1000
    c+1
    !inner{ps_on}
  Wend
  !boom
.ps_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{left_and_entered_again}
  !outer{ag_on}
.ag_again
  While c<4
    c+1
    !inner{ag_on}
    If c=2 Then Goto ag_again
  Wend
  !boom
.ag_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{error_in_handler}           ; it enters the handler again
  !outer{eh_on}
  If k
    SetErr
      b+1
      If b<3 Then !boom
      If b=3 Then Goto eh_in
      GetReg d0,sp0:MOVE.l d0,a7
      Goto eh_on
    End SetErr
    !boom
.eh_in
  EndIf
  !boom
.eh_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,3,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{while_popped}
  !outer{pw_on}
  While c<3
    c+1
    !inner{pw_on}
    If c=2 Then Pop While:Goto pw_out
  Wend
.pw_out
  !boom
.pw_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{repeat_popped}
  !outer{pr_on}
  Repeat
    c+1
    !inner{pr_on}
    If c=2 Then Pop Repeat:Goto pr_out
  Until c=3
.pr_out
  !boom
.pr_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{if_popped}
  !outer{pi_on}
  If k
    !inner{pi_on}
    Pop If
    Goto pi_out
  EndIf
.pi_out
  !boom
.pi_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{select_popped_number}       ; in a Case
  !outer{po1_on}
  Select k
    Case 1
      !inner{po1_on}
      Pop Select
      Goto po1_out
  End Select
.po1_out
  !boom
.po1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{select_popped_first_number} ; in front of the first Case
  !outer{po1f_on}
  Select k
    !inner{po1f_on}
    Pop Select
    Goto po1f_out
    Case 1
      c+1
  End Select
.po1f_out
  !boom
.po1f_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{select_popped_string}       ; in a Case
  !outer{po2_on}
  Select "abc"
    Case "abc"
      !inner{po2_on}
      Pop Select
      Goto po2_out
  End Select
.po2_out
  !boom
.po2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{select_popped_first_string} ; in front of the first Case
  !outer{po2f_on}
  Select "abc"
    !inner{po2f_on}
    Pop Select
    Goto po2f_out
    Case "abc"
      c+1
  End Select
.po2f_out
  !boom
.po2f_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{popped_before}              ; the Pop in front of the SetErr
  !outer{pb_on}
  While c<3
    c+1
    If c=2 Then Pop While:Goto pb_out
    !inner{pb_on}
  Wend
.pb_out
  !boom
.pb_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{popped_two}                 ; from the inside out
  !outer{pt_on}
  While c<3
    c+1
    !inner{pt_on}
    Repeat
      !inner{pt_on}
      Pop Repeat
      Pop While
      Goto pt_out
    Until c=3
  Wend
.pt_out
  !boom
.pt_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_gosub}                  ; the block of the caller keeps its handler
  Goto pg_go
.pg_sub
  If k
    Pop Gosub
    Pop If
    Goto pg_back
    !inner{pg_on}
  EndIf
  Return
.pg_go
  a=0:b=0:v=0:k=1
  If k
    !sp{sp0}
    SetErr
      !sp{v}
      a+1
      Goto pg_on
    End SetErr
    Gosub pg_sub
.pg_back
    !boom
  EndIf
.pg_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
