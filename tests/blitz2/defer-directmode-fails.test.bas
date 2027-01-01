; defer-directmode-fails (OpenSpec change defer-block-heads, #1477) - lines of the
; debugger's direct mode that call a Function and a subroutine with Defers and
; fail in them, typed by the scripted debugger module (tests/corpus/amiga/
; scriptdbug.c) at the Stop of the case.  The debugger takes the stack back without
; their ends, and their Defer blocks go before (libs/seterrlib reccut).
; Correct: their Defers have not run; the procedures and subroutines behind it have
; their own, also at an error that a handler takes, and at the End of the program.
DEFTYPE .l
Statement df_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement df_inner{}
  Defer df_run{"x"}
  MOVEQ #0,d0:TRAP #0
End Statement
Function.l df_bad{n.l}                ; the line calls it
  Shared bad
  bad+1
  Defer df_run{"y"}
  df_inner{}
  Function Return 1
End Function
Statement df_good{}
  Shared t$
  Defer df_run{"g"}
  t$=t$+"."
End Statement
Statement df_fails{}
  Defer df_run{"f"}
  MOVEQ #0,d0:TRAP #0
End Statement

!TestCase{goes_on}
  Goto df_go
.df_sub                               ; the line calls it
  bad+1
  Defer df_run{"z"}
  df_inner{}
  Return
.df_sub2
  Defer df_run{"s"}
  df_good{}
  t$=t$+","
  Return
.df_go
  t$="":bad=0:x=5
  Stop
  df_good{}
  t$=t$+"/"
  Gosub df_sub2
  t$=t$+"/"
  SetErr
    t$=t$+"h"
    Goto df_on
  End SetErr
  df_fails{}
  t$=t$+"wrong"
.df_on
  ClrErr
  df_good{}
  !CheckEq{bad,2,"lines"}
  !CheckEq{x,5,"result"}
  !CheckStrEq{t$,".g/.g,s/fh.g","order"}
!EndTestCase
