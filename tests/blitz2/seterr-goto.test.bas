; seterr-goto (OpenSpec change seterr-scope, #1466) - a Goto that leaves a
; block ends its handler: down and up, out of the handler, out of nested
; blocks, with and without Pop For.  One inside the block, and one behind a
; Pop Gosub, ends none.  (The ends of the blocks: seterr-blocks.)
; Correct: handler A of the case takes the error behind the block, with its
; own stack.  The original has one handler for the whole program, that of
; the block.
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

Macro again                           ; !again{n,label}: handler B more than n times
  If b>`1
    GetReg d0,sp0:MOVE.l d0,a7
    Goto `2
  EndIf
End Macro

!TestCase{guarded_while}              ; the guarded code leaves its block
  !outer{gw_on}
  While c<3
    c+1
    !inner{gw_on}
    If c=2 Then Goto gw_out
  Wend
.gw_out
  !boom
.gw_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{guarded_repeat}
  !outer{gr_on}
  Repeat
    c+1
    !inner{gr_on}
    If c=2
      Goto gr_out
    EndIf
  Until c=3
.gr_out
  !boom
.gr_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{guarded_case}
  !outer{gc_on}
  Select "abc"
    Case "abc"
      !inner{gc_on}
      Goto gc_out
  End Select
.gc_out
  !boom
.gc_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{up}                         ; to a label further up
  !outer{up_on}
  Goto up_in
.up_out
  !boom
.up_in
  If k
    !inner{up_on}
    Goto up_out
  EndIf
  !boom
.up_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{handler_down}               ; the handler leaves its block
  !outer{hd_on}
  If k
    SetErr
      b+1
      !again{1,hd_on}
      Goto hd_out
    End SetErr
    !boom
  EndIf
.hd_out
  !boom
.hd_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{handler_up}
  !outer{hu_on}
  Goto hu_in
.hu_out
  !boom
.hu_in
  While k
    SetErr
      b+1
      !again{1,hu_on}
      Goto hu_out
    End SetErr
    !boom
  Wend
  !boom
.hu_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{other_branch}               ; into the next branch
  !outer{ob_on}
  If k
    SetErr
      b+1
      !again{1,ob_on}
      Goto ob_else
    End SetErr
    !boom
  Else
.ob_else
    !boom
  EndIf
  !boom
.ob_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{another_attempt}            ; inside the block: the same handler again
  !outer{aa_on}
  If k
    SetErr
      b+1
      !again{3,aa_on}
      If b<3 Then Goto aa_try
      Goto aa_out
    End SetErr
.aa_try
    !boom
  EndIf
.aa_out
  !boom
.aa_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,3,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{inside_block}               ; out of an inner block: that of the outer block stays
  !outer{ib_on}
  Repeat
    SetErr
      b+1
      !again{1,ib_on}
      GetReg d0,sp0:MOVE.l d0,a7
      Goto ib_out
    End SetErr
    If k Then Goto ib_skip
    c+1
.ib_skip
    !boom
  Until k
.ib_out
  !boom
.ib_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{nested_all}                 ; out of three blocks
  !outer{na_on}
  While k
    !inner{na_on}
    Repeat
      !inner{na_on}
      If k
        !inner{na_on}
        Goto na_out
      EndIf
    Until k
  Wend
.na_out
  !boom
.na_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{nested_two}                 ; two of three
  !outer{nt_on}
  While k
    SetErr
      !sp{v}
      a+1
      Goto nt_on
    End SetErr
    Repeat
      !inner{nt_on}
      If k
        !inner{nt_on}
        Goto nt_out
      EndIf
    Until k
.nt_out
    !boom
  Wend
  !boom
.nt_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{without_seterr}             ; out of a block whose inner block has the SetErr
  !outer{ws_on}
  While k
    If k Then Goto ws_out
    Repeat
      !inner{ws_on}
    Until k
  Wend
.ws_out
  !boom
.ws_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{entered_again}
  !outer{ea_on}
.ea_again
  While c<4
    c+1
    !inner{ea_on}
    If c=2 Then Goto ea_again
    If c=3 Then Goto ea_out
  Wend
.ea_out
  !boom
.ea_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_popped}                 ; Pop For and Goto
  !outer{fp_on}
  For i=1 To 3 Step k
    !inner{fp_on}
    If i=2 Then Pop For:Goto fp_out
  Next
.fp_out
  !boom
.fp_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_popped_inner}           ; the SetErr in the inner block
  !outer{fi_on}
  For i=1 To 3 Step k
    If i=2
      !inner{fi_on}
      Pop For
      Goto fi_out
    EndIf
  Next
.fi_out
  !boom
.fi_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_popped_before}          ; the SetErr behind the Pop For in the source
  !outer{fb_on}
  For i=1 To 3 Step k
    If i=2
      Pop For
      Goto fb_out
    EndIf
    !inner{fb_on}
  Next
.fb_out
  !boom
.fb_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_popped_two}
  !outer{f2_on}
  For i=1 To 3 Step k
    !inner{f2_on}
    For j=1 To 3 Step k
      !inner{f2_on}
      If j=2
        Pop For
        Pop For
        Goto f2_out
      EndIf
    Next
  Next
.f2_out
  !boom
.f2_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_in_while}               ; Pop For, and out of the block around it
  !outer{fw_on}
  While k
    !inner{fw_on}
    For j=1 To 3 Step k
      !inner{fw_on}
      If j=2 Then Pop For:Goto fw_out
    Next
  Wend
.fw_out
  !boom
.fw_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_handler}                ; the handler leaves the loop
  !outer{fh_on}
  For i=1 To 3 Step k
    SetErr
      b+1
      !again{1,fh_on}
      Pop For
      Goto fh_out
    End SetErr
    !boom
  Next
.fh_out
  !boom
.fh_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_open}                   ; without Pop For the loop is not left
  !outer{fo_on}
  For i=1 To 3 Step k
    SetErr
      b+1
      !sp{v}
      Pop For
      Goto fo_on
    End SetErr
    !sp{sp1}
    If i=2 Then Goto fo_out
  Next
.fo_out
  !boom
.fo_on
  ClrErr
  !CheckEq{a,0,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp1,0,"stack"}
!EndTestCase

!TestCase{pop_gosub}                  ; behind it the handlers are the caller's
  Goto pg_go
.pg_sub
  If k
    Pop Gosub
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
  !boom
.pg_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
