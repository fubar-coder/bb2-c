; seterr-calls (OpenSpec change seterr-scope, #1466) - each call of a
; subroutine has handlers of its own: the handler of a call that still runs
; takes an error with the stack of that call, and one that ended leaves the
; handler of the call around it in place.  ClrErr acts on the running call.
; (A handler behind the end of its call: compiler-seterr-gosub-ended.)
; Correct: the checks.  The original has one handler for the whole program.
DEFTYPE .l
.sc_boom
  Dc.b "Boom",0
  Even
Macro boom                            ; a runtime error, as deep in the stack as
                                      ; one in a routine of a library
  LEA -16(a7),a7:MOVE.l #sc_boom,d0:TRAP #0
End Macro
.sc_in
  Dc.l $11111111,$22222222,$33333333,$44444444,$55555555,$66666666,$77777777
  Dc.l $88888888,$99999999,$aaaaaaaa,$bbbbbbbb,$cccccccc,$dddddddd
.sc_regs
  Dcb.b 52,0
Function sc_bad{is,want}              ; how many registers differ
  f=0
  For p=0 To 48 Step 4
    If Peek.l(is+p)<>Peek.l(want+p) Then f+1
  Next
  Function Return f
End Function
Statement sc_proc{x}                  ; the error x procedures deep
  If x>1 Then sc_proc{x-1}
  !boom
End Statement
Statement sc_calls{}                  ; a Return and a Pop Gosub of its own
  Shared n
  Gosub sc_ret
  Gosub sc_pop
  Goto sc_end
.sc_ret
  n+1
  Return
.sc_pop
  n+10
  Pop Gosub
.sc_end
End Statement
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro outer                           ; !outer{label}: handler A, goes on at label
  a=0:b=0:v=0:n=0
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto `1
  End SetErr
End Macro
Macro inner                           ; !inner{label}: handler B of a subroutine
  SetErr
    b+1
    GetReg d0,sp0:MOVE.l d0,a7        ; the case goes on without its stack
    Goto `1
  End SetErr
End Macro

!TestCase{running}                    ; the handler returns from its subroutine
  a=0:b=0:v=0:back=0:deep=0
  Goto rn_go
.rn_sub
  !sp{s}
  SetErr
    !sp{v}
    b+1
    Gosub rn_used
    Return
  End SetErr
  Gosub rn_deeper
  a+100
  Return
.rn_deeper
  deep+1
  sc_proc{3}
  Return
.rn_used
  Return
.rn_go
  !sp{sp0}
  Gosub rn_sub
  back+1
  !sp{sp1}
  ClrErr
  !CheckEq{b,1,"handler"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{a,0,"abandoned"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase

!TestCase{outer_again}                ; behind the Return of the handler
  !outer{oa_on}
  Gosub oa_sub
  Gosub oa_other
  Goto oa_on
.oa_sub
  SetErr
    b+1
    If b=2
      GetReg d0,sp0:MOVE.l d0,a7
      Goto oa_on
    EndIf
    Return
  End SetErr
  !boom
  Return
.oa_other
  !boom
  Return
.oa_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,1,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{recursion}                  ; the innermost of 20 calls returns, and
  Dim sp(20)                          ; the error comes in the one around it
  Goto rc_go
.rc_sub
  lvl+1
  !sp{s}
  sp(lvl)=s
  SetErr
    !sp{v}
    b+1
    If v<>sp(19)
      wrong+1
      GetReg d0,sp0:MOVE.l d0,a7
      Goto rc_on
    EndIf
    lvl-1
    back+1
    Return
  End SetErr
  If lvl<20
    Gosub rc_sub
    !sp{s}
    If s<>sp(lvl) Then wrong+1
    If lvl=19 Then !boom
  EndIf
  lvl-1
  back+1
  Return
.rc_go
  lvl=0:b=0:wrong=0:back=0
  !sp{sp0}
  Gosub rc_sub
.rc_on
  !sp{sp1}
  ClrErr
  !CheckEq{b,1,"handler"}
  !CheckEq{wrong,0,"stack"}
  !CheckEq{back,20,"returned"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase

!TestCase{recursion_outer}            ; all calls have returned
  !outer{ro_on}
  lvl=0
  Gosub ro_sub
  Gosub ro_other
  Goto ro_on
.ro_sub
  lvl+1
  !inner{ro_on}
  If lvl<20 Then Gosub ro_sub
  Return
.ro_other
  !boom
  Return
.ro_on
  ClrErr
  !CheckEq{lvl,20,"calls"}
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{for_loop}                   ; the SetErr in a loop of the subroutine
  !outer{fl_on}
  Gosub fl_sub
  Gosub fl_other
  Goto fl_on
.fl_sub
  For i=1 To 3
    !inner{fl_on}
    If i=2
      Pop For
      Goto fl_out
    EndIf
  Next
.fl_out
  Return
.fl_other
  !boom
  Return
.fl_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{inner_loop}                 ; an inner handler of the call has ended;
  a=0:b=0:back=0:uses=0               ; that of the call uses Gosub and For
  !sp{sp0}
  Goto il_go
.il_sub
  !sp{s}
  SetErr
    !sp{v}
    a+1
    Gosub il_used
    For j=1 To 2
      uses+1
    Next
    Return
  End SetErr
  n=2
  For i=1 To n
    !inner{il_on}
  Next
  Gosub il_deeper
  Return
.il_deeper
  !boom
  Return
.il_used
  uses+10
  Return
.il_go
  Gosub il_sub
  back+1
.il_on
  !sp{sp1}
  ClrErr
  !CheckEq{a,1,"handler_of_the_call"}
  !CheckEq{b,0,"loop_handler"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{uses,12,"gosub_and_for"}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase

!TestCase{clrerr_other_call}          ; ClrErr in a subroutine without a SetErr
  !outer{co_on}
  Gosub co_sub
  !boom
  Goto co_on
.co_sub
  ClrErr
  Return
.co_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{clrerr_own_call}            ; two SetErr of one call and a ClrErr
  !outer{cw_on}
  Gosub cw_sub
  Goto cw_on
.cw_sub
  !inner{cw_on}
  !inner{cw_on}
  ClrErr
  !boom
  Return
.cw_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{clrerr_behind_pop}          ; ClrErr in the next call at that place
  b=0:back=0
  !sp{sp0}
  Goto cp_go
.cp_sub
  !inner{cp_on}
  Pop Gosub
  Goto cp_out
.cp_clr
  ClrErr
  Return
.cp_go
  Gosub cp_sub
.cp_out
  Gosub cp_clr
  back+1
.cp_on
  !sp{sp1}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{in_procedure}               ; the Gosub of a procedure
  !outer{ip_on}
  sc_calls{}
  c=n
  !boom
.ip_on
  ClrErr
  !CheckEq{c,11,"calls"}
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase

!TestCase{registers_return}           ; a Return that removes a handler
  Goto rr_go
.rr_sub
  SetErr
    End
  End SetErr
  MOVEM.l sc_in,d0-d7/a0-a3/a6
  Return
.rr_go
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  Gosub rr_sub
  MOVEM.l d0-d7/a0-a3/a6,sc_regs
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  !CheckEq{sc_bad{?sc_regs,?sc_in},0,"kept"}
!EndTestCase

!TestCase{registers_pop}
  Goto rp_go
.rp_sub
  SetErr
    End
  End SetErr
  MOVEM.l sc_in,d0-d7/a0-a3/a6
  Pop Gosub
  Goto rp_out
.rp_go
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  Gosub rp_sub
.rp_out
  MOVEM.l d0-d7/a0-a3/a6,sc_regs
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  !CheckEq{sc_bad{?sc_regs,?sc_in},0,"kept"}
!EndTestCase

!TestCase{blitz_mode}                 ; a Return leaves the source in Blitz mode
  Goto bm_on
  BLITZ
.bm_sub
  Return
  BlitzKeys On                        ; refused in Amiga mode; not run
  AMIGA
.bm_on
  !CheckEq{b,b,"compiled"}
!EndTestCase

!TestCase{ended_by_rts}               ; an assembler RTS keeps the handler of its
  !outer{er_on}                       ; call; the end of a block removes it, also
  Goto er_go                          ; one that has no SetErr of its own
.er_sub
  !inner{er_on}
  RTS
.er_go
  k=1
  Gosub er_sub
  If k
    If k=2
      SetErr
        b+100
        Goto er_on
      End SetErr
    EndIf
  EndIf
  !boom
.er_on
  ClrErr
  !CheckEq{a,1,"outer_handler"}
  !CheckEq{b,0,"handler_of_the_call"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
