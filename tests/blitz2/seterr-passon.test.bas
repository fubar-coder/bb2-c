; seterr-passon (OpenSpec change seterr-scope, #1466) - an error passed on:
; a handler that reaches its End SetErr or runs ErrFail ends, and its error
; is raised again for the handler around it, with the same message.  ErrFail
; outside a handler ends the handler that took the last error.  (Without
; another handler: seterr-passon-reported; before any error:
; seterr-passon-none.)
; Correct: handler A of the case runs once, with the stack of its SetErr and
; the message of the error handler B took.  In the original End SetErr goes
; on behind the handler, and ErrFail gives the error to the debugger.
DEFTYPE .l
.sp_boom
  Dc.b "Boom",0
  Even
.sp_other
  Dc.b "Other",0
  Even
Macro boom                            ; a runtime error, deep in the stack; none
                                      ; after eight (the End SetErr of the
                                      ; original leads here again)
  n+1:If n<9 Then LEA -16(a7),a7:MOVE.l #sp_boom,d0:TRAP #0
End Macro
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro outer                           ; !outer{label}: handler A, goes on at label
  a=0:b=0:c=0:v=0:k=1:n=0:msg=?sp_other
  !sp{sp0}
  SetErr
    PutReg d0,msg
    !sp{v}
    a+1
    Goto `1
  End SetErr
End Macro
Statement sp_fail{}                   ; ErrFail in a procedure
  ErrFail
End Statement

!TestCase{end_seterr}
  !outer{es_on}
  While c<3
    c+1
    SetErr
      b+1
    End SetErr
    If c=2 Then !boom
  Wend
.es_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{c,2,"pass"}
!EndTestCase

!TestCase{end_seterr_for}             ; with the values of loops on the stack
  !outer{ef_on}
  For i=1 To 3 Step k
    For j=1 To 3 Step k
      SetErr
        b+1
        For l=1 To 2
          c+1
        Next
      End SetErr
      !boom
    Next
  Next
.ef_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{three_handlers}             ; from one to the next
  !outer{th_on}
  If k
    SetErr
      b+1
    End SetErr
    Repeat
      SetErr
        b+10
      End SetErr
      If k
        SetErr
          b+100
        End SetErr
        !boom
      EndIf
    Until k
  EndIf
.th_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,111,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{once}                       ; the handler has ended
  !outer{on_on}
  Goto on_go
.on_in
  If k
    SetErr
      b+1
    End SetErr
.on_again
    !boom
  EndIf
.on_go
  SetErr
    PutReg d0,msg
    !sp{v}
    a+1
    If a=1 Then Goto on_in
    If a<4 Then Goto on_again         ; into the block, whose handler ran
    a=1
    Goto on_on
  End SetErr
  !boom
.on_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{clrerr_first}               ; ClrErr in the handler, then its End
  !outer{cf_on}
  If k
    SetErr
      b+1
      ClrErr
    End SetErr
    !boom
  EndIf
.cf_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_in_handler}
  !outer{fa_on}
  While k
    SetErr
      b+1
      ErrFail
      b+100
    End SetErr
    !boom
  Wend
.fa_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_in_for}             ; in a loop of the handler
  !outer{fl_on}
  For i=1 To 3 Step k
    SetErr
      For j=1 To 3 Step k
        b+1
        If j=2 Then ErrFail
      Next
    End SetErr
    !boom
  Next
.fl_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,2,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_after_clrerr}
  !outer{fc_on}
  If k
    SetErr
      b+1
      ClrErr
      If k
        ErrFail
      EndIf
      b+100
    End SetErr
    !boom
  EndIf
.fc_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_procedure}
  !outer{fp_on}
  If k
    SetErr
      b+1
      sp_fail{}
      b+100
    End SetErr
    !boom
  EndIf
.fp_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_behind}             ; behind the handler, in its block
  !outer{fb_on}
  If k
    SetErr
      b+1
      Goto fb_next
    End SetErr
    !boom
.fb_next
    ErrFail
    b+100
  EndIf
.fb_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_block_ended}        ; its handler has gone: the last message
  !outer{fe_on}
  If k
    SetErr
      b+1
      Goto fe_next
    End SetErr
    !boom
  EndIf
.fe_next
  ErrFail
  b+100
.fe_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{errfail_twice}              ; from handler to handler
  !outer{ft_on}
  While k
    SetErr
      b+1
      Goto ft_next
    End SetErr
    If k
      SetErr
        b+10
        Goto ft_next2
      End SetErr
      !boom
.ft_next2
      ErrFail
    EndIf
.ft_next
    ErrFail
    b+100
  Wend
.ft_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,11,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{empty}                      ; the error passes an empty SetErr
  !outer{em_on}
  While k
    SetErr
    End SetErr
    !boom
    k=0
  Wend
.em_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{empty_ends_handler}         ; that of its block
  !outer{ee_on}
  While k
    SetErr
      b+1
      GetReg d0,sp0:MOVE.l d0,a7
      Goto ee_on
    End SetErr
    SetErr
    End SetErr
    !boom
    k=0
  Wend
.ee_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase
