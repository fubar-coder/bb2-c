; defer-calls (OpenSpec change scope-cleanup, #1477) - each call of a
; subroutine has Defers of its own: a Return and a Pop Gosub run all that
; are open in the call, from the inside out, before they touch the call, and
; none of a call around it.  A Return without one to run changes no
; register.  Behind RunErrsOff too, where the compiler writes both inline.
; (The ends of the blocks: defer-blocks; procedures: defer-procedures.)
; Correct: the checks.  t$ is the way through a case: a letter for each
; deferred statement that has run, a dot for the program between them.
DEFTYPE .l
.dl_open                              ; a long per file, 1: open
  Dcb.l 31,0
Statement dl_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement dl_shut{n.l}                ; a file, so to speak
  Shared t$,bad,tb
  If Peek.l(tb+n*4)<>1 Then bad+1
  Poke.l tb+n*4,0
  t$=t$+Chr$(64+n)
End Statement
Statement dl_fail{a$}                 ; it fails
  Shared t$
  t$=t$+a$
  MOVEQ #0,d0:TRAP #0
  t$=t$+"wrong"
End Statement
.dl_in
  Dc.l $11111111,$22222222,$33333333,$44444444,$55555555,$66666666,$77777777
  Dc.l $88888888,$99999999,$aaaaaaaa,$bbbbbbbb,$cccccccc,$dddddddd
.dl_regs
  Dcb.b 52,0
Function.l dl_bad{is.l,want.l}        ; how many registers differ
  f=0
  For p=0 To 48 Step 4
    If Peek.l(is+p)<>Peek.l(want+p) Then f+1
  Next
  Function Return f
End Function
Statement dl_inside{n.l}              ; a Statement with a subroutine of its own
  Shared t$
  Defer dl_run{"S"}
  Gosub di_sub
  t$=t$+"."
  Gosub di_pop
  Goto di_end
.di_sub
  Defer dl_run{Str$(n)}
  If n<3
    Defer dl_run{"I"}
    n+1
    Gosub di_sub
    n-1
  EndIf
  Return
.di_pop
  Defer dl_run{"P"}
  Pop Gosub
  t$=t$+","
.di_end
End Statement
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro

!TestCase{return_from_block}
  t$="":n=0
  !sp{s}
  Gosub rb_sub
  t$=t$+"/"
  n=1
  Gosub rb_sub
  t$=t$+"/"
  !sp{v}
  !CheckStrEq{t$,".BA/,A/","order"}
  !CheckEq{v-s,0,"stack"}
  Goto rb_on
.rb_sub
  Defer dl_run{"A"}
  If n=0
    Defer dl_run{"B"}
    t$=t$+"."
    Return
  EndIf
  t$=t$+","
  Return
.rb_on
!EndTestCase

!TestCase{recursion}
  t$="":i=1:bad=0:ok=0:tb=?dl_open
  !sp{s}
  Gosub rc_sub
  !sp{v}
  !CheckStrEq{t$,".TSRQPONMLKJIHGFEDCBA","order"}
  !CheckEq{bad,0,"own_file"}
  !CheckEq{ok,19,"behind_the_gosub"}
  !CheckEq{v-s,0,"stack"}
  Goto rc_on
.rc_sub
  Poke.l tb+i*4,1
  Defer dl_shut{i}
  If i<20
    i+1
    Gosub rc_sub
    If Peek.l(tb+i*4)=0 AND Peek.l(tb+i*4-4)=1 Then ok+1
    i-1
  Else
    t$=t$+"."
  EndIf
  Return
.rc_on
!EndTestCase

!TestCase{files}                      ; the same with files
  i=0:n=0
  Gosub fl_sub
  For i=0 To 3
    If ReadFile(0,"RAM:defer-calls"+Str$(i))
      Defer CloseFile 0
      FileInput 0
      If Edit$(20)="a line" Then n+1
      DefaultInput
    EndIf
    KillFile "RAM:defer-calls"+Str$(i)
  Next
  !CheckEq{n,4,"closed"}
  Goto fl_on
.fl_sub
  If WriteFile(i,"RAM:defer-calls"+Str$(i))
    Defer CloseFile i
    FileOutput i
    NPrint "a line"
    DefaultOutput
  EndIf
  If i<3
    i+1
    Gosub fl_sub
    i-1
  EndIf
  Return
.fl_on
!EndTestCase

!TestCase{without_defer}              ; the caller's waits
  t$=""
  If 1
    Defer dl_run{"A"}
    Gosub wd_sub
    Gosub wd_pop
.wd_back
    t$=t$+"."
  EndIf
  !CheckStrEq{t$,",.A","order"}
  Goto wd_on
.wd_sub
  t$=t$+","
  Return
.wd_pop
  Pop Gosub
  Goto wd_back
.wd_on
!EndTestCase

!TestCase{pop_gosub}
  t$="":m=3
  !sp{s}
  If 1
    Defer dl_run{"A"}
    Gosub po_1
.po_back
    t$=t$+","
  EndIf
  !sp{v}
  !CheckStrEq{t$,".DC.B,A","order"}
  !CheckEq{v-s,0,"stack"}
  Goto po_on
.po_1
  Defer dl_run{"B"}
  Gosub po_2
.po_2
  Defer dl_run{"C"}
  Defer dl_run{"D"}
  t$=t$+"."
  Pop Gosub
  t$=t$+"."
  Pop Gosub
  Goto po_back
.po_on
!EndTestCase

!TestCase{on_gosub}
  t$=""
  For i=1 To 2
    On i Gosub og_1,og_2
    t$=t$+"/"
  Next
  !CheckStrEq{t$,".A/,B/","order"}
  Goto og_on
.og_1
  Defer dl_run{"A"}
  t$=t$+"."
  Return
.og_2
  Defer dl_run{"B"}
  t$=t$+","
  Return
.og_on
!EndTestCase

!TestCase{in_procedure}
  t$=""
  dl_inside{1}
  !CheckStrEq{t$,"3I2I1.P,S","order"}
!EndTestCase

!TestCase{runerrs_off}                ; the inline code of Return and Pop Gosub
  t$="":n=0
  !sp{s}
  Gosub ro_sub
  t$=t$+"/"
  Gosub ro_pop
.ro_back
  t$=t$+"/"
  !sp{v}
  !CheckStrEq{t$,".BA/.DC,/","order"}
  !CheckEq{v-s,0,"stack"}
  Goto ro_on
.ro_sub
  RunErrsOff
  Defer dl_run{"A"}
  If 1
    Defer dl_run{"B"}
    t$=t$+"."
    Return
  EndIf
  RunErrsOn
.ro_pop
  RunErrsOff
  Defer dl_run{"C"}
  Defer dl_run{"D"}
  t$=t$+"."
  Pop Gosub
  t$=t$+","
  RunErrsOn
  Goto ro_back
.ro_on
!EndTestCase

!TestCase{registers}                  ; no Defer of the call: none changed
  t$="":n=0
  Defer dl_run{"wrong"}               ; of the case
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  Gosub rg_sub
  MOVEM.l d0-d7/a0-a3/a6,dl_regs
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  !CheckEq{dl_bad{?dl_regs,?dl_in},0,"no_defer"}
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  Gosub rg_handler
  MOVEM.l d0-d7/a0-a3/a6,dl_regs
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  !CheckEq{dl_bad{?dl_regs,?dl_in},0,"handler_only"}
  !CheckStrEq{t$,"","order"}
  Goto rg_on
.rg_sub
  If n Then Defer dl_run{"wrong"}
  MOVEM.l dl_in,d0-d7/a0-a3/a6
  Return
.rg_handler
  SetErr
    n+1
  End SetErr
  MOVEM.l dl_in,d0-d7/a0-a3/a6
  Return
.rg_on
!EndTestCase

!TestCase{registers_block}            ; the end of a block: D0, or none changed
  t$="":n=0
  If 1
    Defer dl_run{"A"}
    MOVE.l #$12345678,d0
  EndIf
  MOVE.l d0,dl_regs
  !CheckEq{Peek.l(?dl_regs),$12345678,"d0"}
  MOVEM.l d2-d7/a2-a3/a6,-(a7)
  If 1
    If n
      Defer dl_run{"wrong"}
    EndIf
    SetErr
      n+1
    End SetErr
    MOVEM.l dl_in,d0-d7/a0-a3/a6
  EndIf
  MOVEM.l d0-d7/a0-a3/a6,dl_regs
  MOVEM.l (a7)+,d2-d7/a2-a3/a6
  !CheckEq{dl_bad{?dl_regs,?dl_in},0,"handler_only"}
  !CheckStrEq{t$,"A","order"}
!EndTestCase

!TestCase{fails_at_return}            ; the call is still whole when a statement fails
  t$=""
  !sp{s}
  For n=1 To 2
    Gosub fr_sub
    t$=t$+"/"
  Next
  Gosub fr_off
  t$=t$+"/"
  Gosub fr_pop
  t$=t$+"/"
  Gosub fr_popoff
  t$=t$+"/"
  !sp{v}
  !CheckStrEq{t$,"BAh/BAh/Ch/Dh/Eh/","order"}
  !CheckEq{v-s,0,"stack"}
  Goto fr_on
.fr_sub
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  If 1
    Defer dl_fail{"A"}
    Defer dl_run{"B"}
    Return
  EndIf
.fr_off
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  RunErrsOff
  If 1
    Defer dl_fail{"C"}
    Return
  EndIf
  RunErrsOn
.fr_pop
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  If 1
    Defer dl_fail{"D"}
    Pop Gosub
  EndIf
  t$=t$+"wrong"
  End
.fr_popoff
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  RunErrsOff
  If 1
    Defer dl_fail{"E"}
    Pop Gosub
  EndIf
  RunErrsOn
  t$=t$+"wrong"
  End
.fr_on
!EndTestCase
