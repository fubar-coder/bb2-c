; defer-handled (OpenSpec change scope-cleanup, #1477) - a handler takes an
; error: the Defers of all calls and blocks that the error leaves run first,
; the newest first, with the stack and the variables of their calls; those of
; the block of the handler and further out wait.  A deferred statement that
; fails does not run again, and the others run as after any other error, those
; of its own block too; of several errors the last one arrives.  (The error in
; the block of the handler itself: defer-blocks; End and no handler: defer-end, defer-reported.)
; Correct: the checks.  t$ is the way through a case: a letter for each
; deferred statement that has run, h for a handler, a dot for the program.
DEFTYPE .l
.dh_boom
  Dc.b "Boom",0
  Even
.dh_second
  Dc.b "Second",0
  Even
.dh_third
  Dc.b "Third",0
  Even
Macro raise
  MOVE.l #dh_`1,d0:TRAP #0
End Macro
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro
Macro took                            ; the first statement of a handler
  PutReg d0,m
  PutReg a4,f4
  PutReg a5,f5
End Macro
Macro regs                            ; what every handler must find
  PutReg a4,w4
  PutReg a5,w5
End Macro
Statement dh_run{a$}                  ; it builds strings of its own
  Shared t$
  u$="<"+a$
  u$=u$+">"
  t$=t$+Mid$(u$,2,Len(u$)-2)
End Statement
Statement dh_fail{a$}
  Shared t$
  t$=t$+a$
  !raise{second}
  t$=t$+"wrong"
End Statement
Statement dh_fail3{a$}                ; with another message
  Shared t$
  t$=t$+a$
  !raise{third}
  t$=t$+"wrong"
End Statement
Statement dh_inner{n.l}
  l$="in"+Str$(n)
  k=n+1
  Defer dh_run{l$+Str$(k)}
  For i=1 To 3
    Select i
      Case 2
        Defer dh_run{"s"}
        !raise{boom}
    End Select
  Next
End Statement
Statement dh_outer{n.l}
  l$="out"+Str$(n)
  Defer dh_run{l$}
  Gosub do_sub
  Goto do_end
.do_sub
  Defer dh_run{"g"}
  dh_inner{n*2}
  Return
.do_end
End Statement
Function$ dh_text{n.l}                ; called in a string expression
  l$="text"+Str$(n)
  Defer dh_run{l$}
  If n=1 Then !raise{boom}
  Function Return l$
End Function
Function$ dh_endfails{n.l}            ; the statement fails at the end
  Defer dh_run{"x"}
  Defer dh_fail{"F"}
  Defer dh_run{"y"}
  Function Return "never"
End Function
Statement dh_lost{}                   ; an error in a library: any A4 and A5
  l$="local"
  Defer dh_run{l$}
  MOVEQ #1,d0
  MOVE.l d0,a4
  MOVE.l d0,a5
  !raise{boom}
End Statement
Statement dh_memory{}                 ; in memlib: more than there is
  l$="mem"
  Defer dh_run{l$}
  MOVE.l #$7ffffff0,d0
  TokeJsr $c000
End Statement
Statement dh_own{a$}                  ; a deferred Statement: its own Defers run
  Defer dh_run{a$}
  If 1
    Defer dh_run{"o"}
    !raise{second}
  EndIf
End Statement
Statement dh_blocks{}                 ; it fails at the end of a block of its own
  Defer dh_run{"q"}
  If 1
    Defer dh_run{"r"}
    Defer dh_fail{"F"}
  EndIf
End Statement
Statement dh_down{n.l}
  Defer dh_run{Chr$(64+n)}
  If n<20
    dh_down{n+1}
  Else
    !raise{boom}
  EndIf
End Statement
Statement dh_big{n.l}                 ; local memory, in use when the error comes
  l$=String$("x",4000)
  Defer dh_run{Str$(Len(l$))}
  If n=3 Then !raise{boom}
  dh_big{n+1}
End Statement

!TestCase{nested_calls}
  t$="":m=0
  !sp{s}
  !regs
  SetErr
    !took
    !sp{v}
    t$=t$+"h"
    Goto nc_on
  End SetErr
  Defer dh_run{"M"}                   ; the block of the handler: it waits
  If 1
    Defer dh_run{"B"}
    dh_outer{3}
  EndIf
  t$=t$+"wrong"
.nc_on
  t$=t$+"."
  !CheckStrEq{t$,"sin67gout3Bh.","order"}
  !CheckStrEq{Peek$(m),"Boom","message"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{f4-w4,0,"a4"}
  !CheckEq{f5-w5,0,"a5"}
!EndTestCase

!TestCase{string_function}            ; the string work area is right behind it
  t$="":m=0
  For n=1 To 2
    SetErr
      !took
      t$=t$+"h"
      Goto sf_on
    End SetErr
    a$="abc"+dh_text{n}+"d"
.sf_on
  Next
  !CheckStrEq{t$,"text1htext2","order"}
  !CheckStrEq{a$,"abctext2d","text"}
  b$="a"+Str$(7)+"b"
  !CheckStrEq{b$,"a7b","behind"}
!EndTestCase

!TestCase{any_registers}
  t$="":m=0
  !regs
  For i=1 To 2
    SetErr
      !took
      t$=t$+"h"
      Goto ar_on
    End SetErr
    Defer dh_run{"P"}
    If i=1 Then dh_lost{}:t$=t$+"wrong" Else dh_memory{}:t$=t$+"wrong"
.ar_on
    t$=t$+"."
    !CheckEq{f4-w4,0,"a4"}
    !CheckEq{f5-w5,0,"a5"}
  Next
  !CheckStrEq{t$,"localh.Pmemh.P","order"}
  !CheckStrEq{Peek$(m),"Out of Memory!","message"}
!EndTestCase

!TestCase{many_calls}                 ; more than eight entries
  t$=""
  SetErr
    t$=t$+"h"
    Goto mc_on
  End SetErr
  dh_down{1}
.mc_on
  !CheckStrEq{t$,"TSRQPONMLKJIHGFEDCBAh","order"}
!EndTestCase

!TestCase{local_memory}               ; freed behind the statements
  For n=1 To 30
    t$=""
    SetErr
      t$=t$+"h"
      Goto lm_on
    End SetErr
    dh_big{1}
.lm_on
    If n=5 Then a=AvailMem_(0)
  Next
  b=AvailMem_(0)
  !CheckStrEq{t$,"400040004000h","order"}
  !Check{a-b<4000,"freed"}
!EndTestCase

!TestCase{end_seterr}                 ; B passes its error on to A
  t$="":m=0
  SetErr
    !took
    t$=t$+"a"
    Goto es_on
  End SetErr
  If 1
    Defer dh_run{"1"}
    SetErr
      t$=t$+"b"
    End SetErr
    Defer dh_run{"2"}
    !raise{boom}
  EndIf
  t$=t$+"wrong"
.es_on
  !CheckStrEq{t$,"b21a","order"}
  !CheckStrEq{Peek$(m),"Boom","message"}
!EndTestCase

!TestCase{other_defers}               ; those of the block of B and the outer A run
  t$="":n=0
  !sp{s}
  Gosub od_sub
  t$=t$+"/"
  Gosub od_all
  t$=t$+"/"
  n=1
  Gosub od_sub
  t$=t$+"/"
  !sp{v}
  !CheckStrEq{t$,"CBhA/CBAh/.A/","order"}
  !CheckEq{v-s,0,"stack"}
  Goto od_on
.od_sub
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  Defer dh_run{"A"}
  If n=0
    Defer dh_fail{"B"}
    Defer dh_run{"C"}
    Return
  EndIf
  t$=t$+"."
  Return
.od_all                               ; all three in the inner block
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  If 1
    Defer dh_run{"A"}
    Defer dh_fail{"B"}
    Defer dh_run{"C"}
    Return
  EndIf
.od_on
!EndTestCase

!TestCase{not_from_a_defer}           ; it waits for the Return of the handler
  t$=""
  !sp{s}
  Gosub nf_sub
  t$=t$+"/"
  !sp{v}
  !CheckStrEq{t$,"Bh.A/","order"}
  !CheckEq{v-s,0,"stack"}
  Goto nf_on
.nf_sub
  Defer dh_run{"A"}
  SetErr
    t$=t$+"h."
    Return
  End SetErr
  If 1
    Defer dh_run{"B"}
    !raise{boom}
  EndIf
.nf_on
!EndTestCase

!TestCase{defer_of_the_caller}
  t$=""
  If 1
    Defer dh_run{"M"}
    Gosub dc_sub
    t$=t$+"."
  EndIf
  !CheckStrEq{t$,"FEh.M","order"}
  Goto dc_on
.dc_sub
  SetErr
    t$=t$+"h"
    Return
  End SetErr
  If 1
    Defer dh_run{"E"}
    Defer dh_fail{"F"}
    Return
  EndIf
.dc_on
!EndTestCase

!TestCase{end_of_a_block}
  t$="":m=0
  SetErr
    !took
    t$=t$+"h"
    Goto eb_on
  End SetErr
  If 1
    Defer dh_run{"E"}
    Defer dh_fail{"F"}
  EndIf
  t$=t$+"wrong"
.eb_on
  !CheckStrEq{t$,"FEh","order"}
  !CheckStrEq{Peek$(m),"Second","message"}
!EndTestCase

!TestCase{end_of_a_function}
  t$="":m=0:a$=""
  SetErr
    !took
    t$=t$+"h"
    Goto ef_on
  End SetErr
  a$="abc"+dh_endfails{1}
  t$=t$+"wrong"
.ef_on
  !CheckStrEq{t$,"yFxh","order"}
  !CheckStrEq{a$,"","result"}
  !CheckStrEq{Peek$(m),"Second","message"}
!EndTestCase

!TestCase{in_loops}                   ; the end of a pass, a Pop and a Goto
  t$="":w=0
  !sp{s}
  SetErr
    t$=t$+"h"
    w+1
    On w Goto il_1,il_2,il_3,il_4,il_5
  End SetErr
  For i=1 To 3
    Defer dh_fail{"F"}
  Next
  t$=t$+"wrong"
.il_1
  n=0
  While n<3
    n+1
    Defer dh_fail{"W"}
  Wend
  t$=t$+"wrong"
.il_2
  Repeat
    Defer dh_fail{"R"}
  Until 1
  t$=t$+"wrong"
.il_3
  For i=1 To 3
    Defer dh_fail{"P"}
    Pop For
    t$=t$+"wrong"
    Goto il_4
  Next
  t$=t$+"wrong"
.il_4
  Repeat
    Defer dh_fail{"G"}
    If 1 Then Goto il_5
  Forever
.il_5
  !sp{v}
  !CheckStrEq{t$,"FhWhRhPhGh","order"}
  !CheckEq{v-s,0,"stack"}
!EndTestCase

!TestCase{two_blocks}                 ; one exit leaves both: what is left of the two
  t$=""                               ; runs in front of the handler
  Defer dh_run{"M"}
  SetErr
    t$=t$+"h"
    Goto tb_on
  End SetErr
  If 1
    Defer dh_run{"A"}
    If 1
      Defer dh_run{"B"}
      Defer dh_fail{"F"}
      Goto tb_wrong
    EndIf
  EndIf
.tb_wrong
  t$=t$+"wrong"
.tb_on
  !CheckStrEq{t$,"FBAh","order"}
!EndTestCase

!TestCase{while_it_unwinds}           ; a second error, in a Defer the first one runs
  t$="":m=0
  Defer dh_run{"M"}
  SetErr
    !took
    t$=t$+"h"
    Goto wu_on
  End SetErr
  If 1
    Defer dh_run{"A"}
    Defer dh_fail{"B"}
    Defer dh_run{"C"}
    !raise{boom}
  EndIf
.wu_on
  !CheckStrEq{t$,"CBAh","order"}
  !CheckStrEq{Peek$(m),"Second","message"}
!EndTestCase

!TestCase{last_error}                 ; C and B fail: one start, with the message of B
  t$="":m=0
  !sp{s}
  SetErr
    !took
    !sp{v}
    t$=t$+"h"
    Goto le_on
  End SetErr
  If 1
    Defer dh_run{"A"}
    Defer dh_fail{"B"}
    Defer dh_fail3{"C"}
  EndIf
  t$=t$+"wrong"
.le_on
  !CheckStrEq{t$,"CBAh","order"}
  !CheckStrEq{Peek$(m),"Second","message"}
  !CheckEq{v-s,0,"stack"}
!EndTestCase

!TestCase{all_fail}                   ; of blocks and calls, more than eight entries
  t$="":m=0
  SetErr
    !took
    t$=t$+"h"
    Goto af_on
  End SetErr
  If 1
    Defer dh_fail3{"1"}
    Defer dh_fail{"2"}
    Gosub af_sub
  EndIf
  t$=t$+"wrong"
.af_on
  !CheckStrEq{t$,"987654321h","order"}
  !CheckStrEq{Peek$(m),"Third","message"}
  Goto af_end
.af_sub
  Defer dh_fail{"3"}
  Defer dh_fail{"4"}
  If 1
    Defer dh_fail{"5"}
    Defer dh_fail{"6"}
    Defer dh_fail{"7"}
    Defer dh_fail{"8"}
    Defer dh_fail{"9"}
    Return
  EndIf
.af_end
!EndTestCase

!TestCase{own_defers}                 ; what the failing Statement has executed runs
  t$=""
  SetErr
    t$=t$+"h"
    Goto ow_1
  End SetErr
  If 1
    Defer dh_run{"n"}
    Defer dh_own{"p"}
  EndIf
  t$=t$+"wrong"
.ow_1
  t$=t$+"/"
  SetErr
    t$=t$+"h"
    Goto ow_2
  End SetErr
  If 1
    Defer dh_run{"n"}
    Defer dh_blocks{}
  EndIf
  t$=t$+"wrong"
.ow_2
  !CheckStrEq{t$,"opnh/Frqnh","order"}
!EndTestCase

!TestCase{again_behind_handler}       ; A waits behind the failed F and is reached again
  t$="":n=0
  Gosub da_sub
  t$=t$+"/"
  !CheckStrEq{t$,"Fh.A/","order"}
  Goto da_on
.da_sub
  SetErr
    t$=t$+"h"
    Goto da_again
  End SetErr
.da_again
  Defer dh_run{"A"}
  n+1
  If n=1
    Defer dh_fail{"F"}
    Return
  EndIf
  t$=t$+"."
  Return
.da_on
!EndTestCase
