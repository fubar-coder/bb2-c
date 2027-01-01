; defer-end (OpenSpec change scope-cleanup, #1477) - End runs the open Defers
; of all calls and blocks, the newest first, before the libraries end.  An
; End in a deferred statement ends that statement, and the older ones run.
; (The end of the source: defer-source-end; with an error: defer-end-handler.)
; Correct: the check of de_last, which the first Defer of each case calls, so
; that it runs last; the return code is 0 and nothing is left allocated.
DEFTYPE .l
Statement de_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Statement de_last{want$}
  Shared t$
  !CheckStrEq{t$,want$,"order"}
End Statement
Statement de_ends{a$}                 ; a deferred End
  Shared t$
  t$=t$+a$
  Defer de_run{"e"}
  If 1
    Defer de_run{"i"}
    End
  EndIf
  t$=t$+"wrong"
End Statement
Statement de_inner{n.l}
  l$="in"+Str$(n)
  Defer de_run{l$}
  For i=1 To 2
    Select i
      Case 2
        Defer de_run{"c"}
        Gosub di_sub
    End Select
  Next
  Statement Return
.di_sub
  Defer de_run{"g"}
  End
End Statement
Function$ de_outer{n.l}
  Defer de_run{"out"+Str$(n)}
  de_inner{n+1}
  Function Return "never"
End Function
Statement de_file{}
  Shared t$
  t$=t$+Str$(Lof(0))
End Statement
Statement de_down{n.l}
  Defer de_run{Chr$(64+n)}
  If n<20 Then de_down{n+1}
  End
End Statement

!TestCase{main_program}
  t$=""
  Defer de_last{"BA"}
  Defer de_run{"A"}
  Defer de_run{"B"}
  End
!EndTestCase

!TestCase{blocks}
  t$="":n=0
  Defer de_last{"CBA"}
  While n<3
    n+1
    Defer de_run{"A"}
    If n=1
      Defer de_run{"B"}
      Select n
        Case 1
          Defer de_run{"C"}
          End
      End Select
    EndIf
  Wend
  t$=t$+"wrong"
!EndTestCase

!TestCase{procedures}                 ; in a Function called in a string expression
  t$=""
  Defer de_last{"gcin4out3S"}
  Gosub pr_sub
  t$=t$+"wrong"
.pr_sub
  Defer de_run{"S"}
  a$="abc"+de_outer{3}
  t$=t$+"wrong"
  Return
!EndTestCase

!TestCase{in_a_statement}             ; at the end of a block, and below it
  t$=""
  Defer de_last{"CPieBA"}
  Defer de_run{"A"}
  If 1
    Defer de_run{"B"}
    Defer de_ends{"P"}
    Defer de_run{"C"}
  EndIf
  t$=t$+"wrong"
!EndTestCase

!TestCase{in_a_statement_at_end}
  t$=""
  Defer de_last{"CPieQieA"}
  Defer de_run{"A"}
  Defer de_ends{"Q"}
  Defer de_ends{"P"}
  Defer de_run{"C"}
  End
!EndTestCase

!TestCase{handlers}                   ; handlers only go
  t$=""
  Defer de_last{"BA"}
  Defer de_run{"A"}
  SetErr
    t$=t$+"wrong"
  End SetErr
  If 1
    SetErr
      t$=t$+"wrong"
    End SetErr
    Defer de_run{"B"}
    End
  EndIf
!EndTestCase

!TestCase{libraries}                  ; they have not ended
  t$=""
  If WriteFile(0,"RAM:defer-end")
    FileOutput 0
    NPrint "abc"
    DefaultOutput
    Defer de_last{"4"}
    Defer de_file{}
    End
  EndIf
!EndTestCase

!TestCase{many}
  t$=""
  Defer de_last{"TSRQPONMLKJIHGFEDCBA"}
  de_down{1}
!EndTestCase
