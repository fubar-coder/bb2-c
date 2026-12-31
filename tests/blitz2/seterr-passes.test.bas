; seterr-passes (OpenSpec change seterr-pass-scope, #1475) - the handler of a
; SetErr in the body of a loop ends with the pass that installed it: in front
; of the Next, the Wend, the condition of Until or the Forever.  So an error
; in front of the SetErr, or in the condition of While and Until, goes to the
; handler outside the loop in every pass.  (An error in Next:
; seterr-passes-next; the end of the loop: seterr-blocks,
; compiler-seterr-for-ended.)
; Correct: handler A of the case takes the error, with its own stack, in the
; pass c.  The original has one handler for the whole program, that of the
; pass before.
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
Macro inner                           ; !inner{label}: handler B of a loop
  SetErr
    b+1
    GetReg d0,sp0:MOVE.l d0,a7
    Goto `1
  End SetErr
End Macro
Function.l sb_less{x.l,bad.l,n.l}     ; x<n, an error for x=bad
  If x=bad
    MOVE.l #sb_boom,d0:TRAP #0
  EndIf
  Function Return x<n
End Function

!TestCase{for_front_1}                ; in front of the SetErr
  !outer{forfront1_on}
  For i=1 To 3 Step k
    c+1
    If c=1 Then !boom
    !inner{forfront1_on}
  Next
.forfront1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{for_front_2}
  !outer{forfront2_on}
  For i=1 To 3 Step k
    c+1
    If c=2 Then !boom
    !inner{forfront2_on}
  Next
.forfront2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{for_front_3}
  !outer{forfront3_on}
  For i=1 To 3 Step k
    c+1
    If c=3 Then !boom
    !inner{forfront3_on}
  Next
.forfront3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,3,"pass"}
!EndTestCase

!TestCase{while_front_1}              ; in front of the SetErr
  !outer{whilefront1_on}
  While c<3
    c+1
    If c=1 Then !boom
    !inner{whilefront1_on}
  Wend
.whilefront1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{while_front_2}
  !outer{whilefront2_on}
  While c<3
    c+1
    If c=2 Then !boom
    !inner{whilefront2_on}
  Wend
.whilefront2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{while_front_3}
  !outer{whilefront3_on}
  While c<3
    c+1
    If c=3 Then !boom
    !inner{whilefront3_on}
  Wend
.whilefront3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,3,"pass"}
!EndTestCase

!TestCase{repeat_front_1}             ; in front of the SetErr
  !outer{repeatfront1_on}
  Repeat
    c+1
    If c=1 Then !boom
    !inner{repeatfront1_on}
  Until c=3
.repeatfront1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{repeat_front_2}
  !outer{repeatfront2_on}
  Repeat
    c+1
    If c=2 Then !boom
    !inner{repeatfront2_on}
  Until c=3
.repeatfront2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{repeat_front_3}
  !outer{repeatfront3_on}
  Repeat
    c+1
    If c=3 Then !boom
    !inner{repeatfront3_on}
  Until c=3
.repeatfront3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,3,"pass"}
!EndTestCase

!TestCase{forever_front_1}            ; in front of the SetErr
  !outer{foreverfront1_on}
  Repeat
    c+1
    If c=1 Then !boom
    !inner{foreverfront1_on}
  Forever
.foreverfront1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{forever_front_2}
  !outer{foreverfront2_on}
  Repeat
    c+1
    If c=2 Then !boom
    !inner{foreverfront2_on}
  Forever
.foreverfront2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{forever_front_3}
  !outer{foreverfront3_on}
  Repeat
    c+1
    If c=3 Then !boom
    !inner{foreverfront3_on}
  Forever
.foreverfront3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,3,"pass"}
!EndTestCase

!TestCase{while_condition_1}          ; no pass yet
  !outer{whilecondition1_on}
  While sb_less{c,0,3}
    c+1
    !inner{whilecondition1_on}
  Wend
.whilecondition1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,0,"pass"}
!EndTestCase

!TestCase{while_condition_2}
  !outer{whilecondition2_on}
  While sb_less{c,1,3}
    c+1
    !inner{whilecondition2_on}
  Wend
.whilecondition2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{while_condition_3}
  !outer{whilecondition3_on}
  While sb_less{c,2,3}
    c+1
    !inner{whilecondition3_on}
  Wend
.whilecondition3_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{until_condition_1}
  !outer{untilcondition1_on}
  Repeat
    c+1
    !inner{untilcondition1_on}
  Until sb_less{c,1,3}=0
.untilcondition1_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1,"pass"}
!EndTestCase

!TestCase{until_condition_2}
  !outer{untilcondition2_on}
  Repeat
    c+1
    !inner{untilcondition2_on}
  Until sb_less{c,2,3}=0
.untilcondition2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{skipped}                    ; the handler of the first pass
  !outer{skipped_on}
  Repeat
    c+1
    If c=2 Then Goto skipped_skip
    !inner{skipped_on}
.skipped_skip
    If c=2 Then !boom
  Until c=3
.skipped_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{next_list}                  ; Next w,i, the end of both loops
  !outer{nextlist_on}
  For i=1 To 2 Step k
    c+1
    If c=5 Then !boom
    !inner{nextlist_on}
    For w.w=1 To 2 Step k
      c+1
      If c=99 Then !boom
      !inner{nextlist_on}
  Next w,i
  !boom
.nextlist_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,6,"pass"}
!EndTestCase

!TestCase{next_list_front}            ; in the second pass of the outer one
  !outer{nextlistfront_on}
  For i=1 To 2 Step k
    c+1
    If c=4 Then !boom
    !inner{nextlistfront_on}
    For w.w=1 To 2 Step k
      c+1
      !inner{nextlistfront_on}
  Next w,i
.nextlistfront_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,4,"pass"}
!EndTestCase

!TestCase{next_list_inner}            ; in the second pass of the inner one
  !outer{nextlistinner_on}
  For i=1 To 2 Step k
    SetErr                            ; not reached
      b+1
      GetReg d0,sp0:MOVE.l d0,a7
      Goto nextlistinner_on
    End SetErr
    ClrErr
    For w.w=1 To 2 Step k
      c+1
      If c=2 Then !boom
      !inner{nextlistinner_on}
  Next w,i
.nextlistinner_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{handler_stays_in_pass}      ; the handler leaves with Goto to the Wend
  !outer{handlerstaysinpass_on}
  While c<3
    c+1
    If c=2 Then !boom
    SetErr
      b+1
      Goto handlerstaysinpass_next
    End SetErr
    !boom
.handlerstaysinpass_next
  Wend
.handlerstaysinpass_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{handler_begins_pass}        ; the handler leaves the loop to in front of it
  !outer{handlerbeginspass_on}
.handlerbeginspass_again
  Repeat
    c+1
    If c=2 Then !boom
    SetErr
      b+1
      If b>1 Then Goto handlerbeginspass_on
      Goto handlerbeginspass_again
    End SetErr
    !boom
  Until c=3
.handlerbeginspass_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{on_goto_left}               ; On..Goto leaves the block inside
  !outer{ongotoleft_on}
  While c<3
    c+1
    If c=2 Then !boom
    !inner{ongotoleft_on}
    If k
      !inner{ongotoleft_on}
      On k Goto ongotoleft_next
    EndIf
.ongotoleft_next
  Wend
.ongotoleft_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{no_pass}
  !outer{nopass_on}
  For i=1 To 0
    !inner{nopass_on}
  Next
  While c
    !inner{nopass_on}
  Wend
  !boom
.nopass_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,0,"pass"}
!EndTestCase

!TestCase{nested_loops}
  !outer{nestedloops_on}
  While c<9
    c+1
    If c=4 Then !boom
    !inner{nestedloops_on}
    Repeat
      c+1
      !inner{nestedloops_on}
    Until c=3
  Wend
.nestedloops_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,4,"pass"}
!EndTestCase

!TestCase{own_handler_in_each_pass}   ; behind the SetErr nothing changes
  !outer{oh_on}
  For i=1 To 3 Step k
    SetErr
      b+1
      If b<3 Then Goto oh_next
      GetReg d0,sp0:MOVE.l d0,a7
      Goto oh_on
    End SetErr
    c+1
    !boom
.oh_next
  Next
.oh_on
  ClrErr
  !CheckEq{a,0,"outer_handler"}
  !CheckEq{b,3,"loop_handler"}
  !CheckEq{c,3,"pass"}
!EndTestCase

!TestCase{passes_1000}
  !outer{pm_on}
  Repeat
    c+1
    If c=1000 Then !boom
    !inner{pm_on}
  Forever
.pm_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{c,1000,"pass"}
!EndTestCase
