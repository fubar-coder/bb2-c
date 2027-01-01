; defer-procedures (OpenSpec change scope-cleanup, #1477) - a Statement or
; Function runs its open Defers at its one end, however it gets there: at
; End Statement or End Function, with Statement Return, Function Return and
; AsmExit, also out of blocks and out of a subroutine of its own.  Its local
; variables are still there, its result does not change, and the Defers of
; the caller wait.  (Subroutines of the program: defer-calls.)
; Correct: the checks.  t$ is the way through a case: the text of each
; deferred statement that has run, a dot for the program between them.
DEFTYPE .l
Statement dp_run{a$}                  ; it builds strings of its own
  Shared t$
  u$="<"+a$
  u$=u$+">"
  t$=t$+Mid$(u$,2,Len(u$)-2)
End Statement
Statement dp_way{way.l}
  Shared t$
  Defer dp_run{"A"+Str$(way)}
  t$=t$+"."
  If way=1
    Statement Return
  EndIf
  For i=1 To way
    Defer dp_run{"F"}
    If way=2 Then Statement Return
    If way=3 Then AsmExit
    If way=4 Then Gosub dw_sub
    If way=5 Then Pop For:Goto dw_end
  Next
  If way=6 Then Goto dw_end
  t$=t$+","
  Goto dw_end
.dw_sub
  Defer dp_run{"G"}
  Statement Return
.dw_end
End Statement
Statement dp_stale{}
  Shared z
  z+1
End Statement
Statement dp_plain{}                  ; no parameter, no local variable
  Shared t$
  Defer dp_run{"P"}
  t$=t$+"."
End Statement
Statement dp_none{n.l}                ; its Defer is not reached
  Shared t$
  t$=t$+"."
  If n=0 Then Statement Return
  Defer dp_run{"N"}
End Statement
Statement dp_around{}                 ; the callee's end is not that of the caller
  Shared t$
  Defer dp_run{"A"}
  dp_plain{}
  dp_none{0}
  dp_none{1}
  t$=t$+","
End Statement
Statement dp_locals{n.l,a$}           ; unchanged variables of the call
  Shared t$
  l$="local"+Str$(n)
  k.w=n+1:q.q=n+0.5
  Defer dp_run{a$+"-"+l$+"-"+Str$(k)+"-"+Str$(q)}
  b$=l$+"other"
  t$=t$+"."
End Statement
Statement dp_down{n.l}                ; a recursion
  Shared t$
  l$=Str$(n)
  Defer dp_run{l$}
  If n<9 Then dp_down{n+1} Else t$=t$+"."
End Statement
Statement dp_wreck{}                  ; it changes what a statement can change
  MOVEM.l dp_rubbish(pc),d0-d7/a0-a3/a6
  Statement Return
.dp_rubbish
  Dcb.l 13,$0badf00d
End Statement
Statement dp_nested{}                  ; a deferred Statement with Defers of its own
  Shared t$
  Defer dp_run{"1"}
  For i=1 To 2
    Defer dp_run{Str$(i+1)}
    Defer dp_plain{}
  Next
  Gosub ne_sub
  Statement Return
.ne_sub
  Defer dp_run{"4"}
  Return
End Statement
Statement dp_rts{n.l}                 ; an end of its own: its Defers have no end
  Shared z
  v=n
  Defer dp_stale{}
  If v
    Defer dp_stale{}
    UNLK a4
    RTS
  EndIf
End Statement
Function.l dp_num{n.l}
  Defer dp_wreck{}
  Function Return n*3
End Function
Function.q dp_quick{n.q}
  Defer dp_run{"q"}
  If n>1 Then Function Return n*2
  Function Return n/2
End Function
Function.f dp_float{n.f}
  Defer dp_wreck{}
  Defer Chr$(65)
  Function Return n*1.5
End Function
Function$ dp_str{n.l}
  l$="result"+Str$(n)
  Defer dp_wreck{}
  Defer dp_run{l$+"-"+Str$(n)}
  If n=2
    Defer dp_run{"two"}
    Function Return l$+"!"
  EndIf
  Function Return l$
End Function
Function$ dp_nothing{}                ; no Function Return
  Defer dp_run{"0"}
End Function
Function.l dp_asm{n.l}
  Defer dp_wreck{}
  MOVE.l #4711,d0
  AsmExit
End Function

!TestCase{ways_out}
  t$="":MOVE.l a7,d0:PutReg d0,s
  For j=1 To 6
    dp_way{j}
    t$=t$+"/"
  Next
  MOVE.l a7,d0:PutReg d0,v
  a$=".A1/.FA2/.FA3/.GFA4/.FA5/.FFFFFFA6/"
  !CheckStrEq{t$,a$,"order"}
  !CheckEq{v-s,0,"stack"}
!EndTestCase

!TestCase{no_locals}
  t$=""
  If 1
    Defer dp_run{"M"}
    dp_plain{}
    t$=t$+"/"
  EndIf
  !CheckStrEq{t$,".P/M","order"}
!EndTestCase

!TestCase{caller_waits}
  t$=""
  dp_around{}
  !CheckStrEq{t$,".P..N,A","order"}
!EndTestCase

!TestCase{local_strings}
  t$=""
  dp_locals{4,"arg"}
  !CheckStrEq{t$,".arg-local4-5-4.5","order"}
!EndTestCase

!TestCase{recursion}
  t$=""
  dp_down{1}
  !CheckStrEq{t$,".987654321","order"}
!EndTestCase

!TestCase{numbers}
  t$=""
  !CheckEq{dp_num{7},21,"long"}
  a=1000+dp_num{5}*2-dp_num{1}
  !CheckEq{a,1027,"in_expression"}
  !CheckQEq{dp_quick{1.25},2.5,"quick"}
  !CheckQEq{dp_quick{1},0.5,"quick_end"}
  !CheckFltNear{dp_float{3},4.5,0.001,"float"}
  !CheckEq{dp_asm{1},4711,"asmexit"}
  !CheckStrEq{t$,"qq","order"}
!EndTestCase

!TestCase{text}
  t$=""
  a$="abc"+dp_str{1}
  !CheckStrEq{a$,"abcresult1","end"}
  a$="abc"+dp_str{2}+"d"+dp_str{3}+Str$(dp_num{2})+"e"
  !CheckStrEq{a$,"abcresult2!dresult36e","in_expression"}
  a$=dp_str{4}
  !CheckStrEq{a$,"result4","alone"}
  !CheckStrEq{t$,"result1-1tworesult2-2result3-3result4-4","order"}
  t$=""
  a$="abc"+dp_nothing{}+"d"
  !CheckStrEq{a$,"abcd","no_result"}
  !CheckStrEq{t$,"0","no_result_order"}
!EndTestCase

!TestCase{nested}
  t$=""
  If 1
    Defer dp_run{"A"}
    Defer dp_nested{}
    Defer dp_run{"B"}
  EndIf
  !CheckStrEq{t$,"B.P2.P341A","order"}
!EndTestCase

!TestCase{own_rts}                    ; the calls behind it have their own Defers and frames
  t$="":z=0:MOVE.l a7,d0:PutReg d0,s:PutReg a4,f
  If 1
    Defer dp_run{"M"}
    dp_rts{1}
    dp_locals{1,"x"}
    t$=t$+"/"
    dp_rts{1}
    dp_down{7}
    t$=t$+"/"
  EndIf
  dp_rts{1}
  !CheckEq{dp_num{2},6,"function"}
  dp_rts{1}
  Gosub or_sub
  t$=t$+"/"
  MOVE.l a7,d0:PutReg d0,v:PutReg a4,g
  !CheckStrEq{t$,".x-local1-2-1.5/.987/M,R/","order"}
  !CheckEq{v-s,0,"stack"}
  !CheckEq{g-f,0,"frame"}
  !Check{z<=8,"each_once_at_most"}
  Goto or_on
.or_sub
  Defer dp_run{"R"}
  t$=t$+","
  Return
.or_on
!EndTestCase
