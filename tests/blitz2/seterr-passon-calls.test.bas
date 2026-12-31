; seterr-passon-calls (OpenSpec change seterr-scope, #1466) - as
; seterr-passon, with subroutines: a handler that calls one with an error of
; its own, one that changes d0 as well, a recursion whose calls each pass the
; error on, and ErrFail behind a subroutine the handler calls.
; Correct: each handler runs once, from the innermost call to the outermost,
; and handler A of the case last, all with the message of the first error.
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
Macro other
  LEA -16(a7),a7:MOVE.l #sp_other,d0:TRAP #0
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

Macro spoil                           ; the registers a handler may change
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  MOVEM.l sp_junk,d0-d7/a0-a3/a6
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  MOVE.l #sp_other,d0
End Macro
.sp_junk
  Dcb.l 13,$55555554

!TestCase{second_error}               ; the handler calls a subroutine with one
  !outer{se_on}
  Goto se_go
.se_sub
  SetErr
    c+1
    Goto se_back
  End SetErr
  !other
.se_back
  Return
.se_go
  If k
    SetErr
      b+1
      Gosub se_sub
    End SetErr
    !boom
  EndIf
.se_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{c,1,"handler_of_the_subroutine"}
!EndTestCase

!TestCase{message_end_seterr}  ; the handler changes d0 before its End SetErr
  !outer{me_on}
  Goto me_go
.me_sub
  SetErr
    c+1
    Goto me_back
  End SetErr
  !other
.me_back
  Return
.me_go
  If k
    SetErr
      PutReg d0,w
      b+1
      w$=Str$(b*1000)+"x"             ; BASIC
      !spoil
      Gosub me_sub                    ; an error of its own
      !spoil
    End SetErr
    !boom
  EndIf
.me_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{c,1,"handler_of_the_subroutine"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{msg-w,0,"same_message"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{message_errfail}  ; the handler changes d0 before ErrFail
  !outer{mf_on}
  Goto mf_go
.mf_sub
  SetErr
    c+1
    Goto mf_back
  End SetErr
  !other
.mf_back
  Return
.mf_go
  If k
    SetErr
      PutReg d0,w
      b+1
      w$=Str$(b*1000)+"x"             ; BASIC
      !spoil
      Gosub mf_sub                    ; an error of its own
      !spoil
      ErrFail
      b+100
    End SetErr
    !boom
  EndIf
.mf_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{c,1,"handler_of_the_subroutine"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckEq{msg-w,0,"same_message"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{second_error_same}          ; the subroutine is that of the handler
  !outer{sm_on}
  Goto sm_go
.sm_sub
  lvl+1
  SetErr
    b+1
    If lvl=2
      lvl-1
      Return                          ; the inner call deals with its own
    EndIf
    Gosub sm_sub
  End SetErr
  If lvl=2 Then !other
  !boom
.sm_go
  lvl=0
  Gosub sm_sub
.sm_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,2,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{lvl,1,"level"}
!EndTestCase

!TestCase{recursion}                  ; three calls, each passes it on
  !outer{rc_on}
  Dim rs(8)
  Goto rc_go
.rc_sub
  lvl+1
  !sp{s}
  rs(lvl)=s
  SetErr
    PutReg d0,m
    !sp{s}
    b+1
    If s<>rs(lvl) Then c+1
    If Peek$(m)<>"Boom" Then c+1
    order=order*10+lvl
    lvl-1
  End SetErr
  If lvl<3 Then Gosub rc_sub
  !boom
.rc_go
  lvl=0:order=0
  Gosub rc_sub
.rc_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,3,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{order,321,"order"}
  !CheckEq{c,0,"stack_and_message"}
!EndTestCase

!TestCase{errfail_recursion}
  !outer{fr_on}
  Goto fr_go
.fr_sub
  lvl+1
  SetErr
    b+1
    If lvl=1 Then c=b
    lvl-1
    ErrFail
  End SetErr
  If lvl<3 Then Gosub fr_sub
  !boom
.fr_go
  lvl=0
  Gosub fr_sub
.fr_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,3,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{c,3,"outermost_last"}
!EndTestCase

!TestCase{errfail_subroutine}         ; it tells the handler to pass the error
  !outer{fs_on}                       ; on, behind one with an error of its own
  Goto fs_go
.fs_own
  SetErr
    c+1
    Goto fs_back
  End SetErr
  !other
.fs_back
  Return
.fs_judge
  fail=1
  Return
.fs_go
  If k
    SetErr
      b+1
      Gosub fs_own
      Gosub fs_judge
      If fail Then ErrFail
      b+100
    End SetErr
    !boom
  EndIf
.fs_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"block_handler"}
  !CheckEq{v-sp0,0,"stack"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckEq{c,1,"handler_of_the_subroutine"}
!EndTestCase
