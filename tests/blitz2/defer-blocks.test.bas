; defer-blocks (OpenSpec change scope-cleanup, #1477) - the statement of a
; Defer runs when the innermost block around it ends: an If, each branch of
; an If and of a Select, the part of a Select in front of its first Case,
; and each pass of a loop, there in front of the Next, the Wend, the
; condition of Until and the Forever.  The last Defer runs first, each once;
; one that is reached again keeps its place.  (Leaving a block: defer-leave;
; Return: defer-calls; procedures: defer-procedures.)
; Correct: the checks.  t$ is the way through a case: a letter for each
; deferred statement that has run, a dot for the program between them.
DEFTYPE .l
Statement db_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Function.l db_dots{n.l}               ; a condition: n letters have run
  Shared t$
  t$=t$+"."
  Function Return Len(t$)>=n
End Function

!TestCase{file_in_if}
  l$="":n=0
  KillFile "RAM:defer-blocks"
  If 1
    If WriteFile(0,"RAM:defer-blocks") Then n+1
    Defer CloseFile 0
    FileOutput 0
    NPrint "a line"
    DefaultOutput
    If Lof(0)=7 Then n+10             ; still open
  End If
  If ReadFile(0,"RAM:defer-blocks")
    Defer CloseFile 0
    FileInput 0
    l$=Edit$(20)
    DefaultInput
  EndIf
  KillFile "RAM:defer-blocks"
  !CheckEq{n,11,"open"}
  !CheckStrEq{l$,"a line","written"}
!EndTestCase

!TestCase{branches}
  t$=""
  For i=0 To 1
    If i
      Defer db_run{"A"}
      t$=t$+"."
    Else
      Defer db_run{"B"}
      t$=t$+","
    EndIf
    t$=t$+"/"
  Next
  !CheckStrEq{t$,",B/.A/","order"}
!EndTestCase

!TestCase{one_line_if}
  t$=""
  For i=0 To 2
    If i=1 Then Defer db_run{"A"}:t$=t$+"." Else Defer db_run{"B"}:t$=t$+","
    t$=t$+"/"
  Next
  !CheckStrEq{t$,",B/.A/,B/","order"}
!EndTestCase

!TestCase{nested_blocks}
  t$=""
  If 1
    Defer db_run{"A"}
    If 1
      Defer db_run{"B"}
      While Len(t$)<1
        Defer db_run{"C"}
        t$=t$+"."
      Wend
      t$=t$+","
    EndIf
    t$=t$+","
  EndIf
  !CheckStrEq{t$,".C,B,A","order"}
!EndTestCase

!TestCase{select_bodies}
  t$=""
  For i=1 To 4
    Select i
      Case 1
        Defer db_run{"A"}
        t$=t$+"."
      Case 2
        Defer db_run{"B"}
      Case 3
        t$=t$+","
      Default
        Defer db_run{"D"}
        t$=t$+"."
    End Select
    t$=t$+"/"
  Next
  !CheckStrEq{t$,".A/B/,/.D/","order"}
!EndTestCase

!TestCase{select_front}               ; in front of the first Case
  t$="":q.q=1.25:k=7
  Select k*3
    Defer db_run{"A"}
    t$=t$+"."
    Case 20
      t$=t$+"wrong"
    Case 21
      Defer db_run{"1"}
      t$=t$+","
  End Select
  t$=t$+"/"
  Select q*3+0.5                      ; with a fraction
    Defer db_run{"B"}
    t$=t$+"."
    Case 4
      t$=t$+"wrong"
    Case 4.25
      t$=t$+"2"
    Default
      t$=t$+"wrong"
  End Select
  t$=t$+"/"
  Select "ab"+Str$(k)
    Defer db_run{"C"}
    t$=t$+"."
    Case "ab"
      t$=t$+"wrong"
    Case "ab7"
      t$=t$+"3"
  End Select
  t$=t$+"/"
  Select k                            ; a Default, and nothing but the End Select
    Defer db_run{"D"}
    Default
      t$=t$+"4"
  End Select
  Select k
    Defer db_run{"E"}
    t$=t$+"."
  End Select
  t$=t$+"/"
  !CheckStrEq{t$,".A,1/.B2/.C3/D4.E/","order"}
!EndTestCase

!TestCase{for_pass}
  t$="":s=2
  For i=1 To 3
    Defer db_run{Str$(i)}
    t$=t$+"."
  Next
  t$=t$+"/"
  For i=1 To 5 Step s
    Defer db_run{Str$(i)}
    t$=t$+"."
  Next i
  !CheckStrEq{t$,".1.2.3/.1.3.5","order"}
  !CheckEq{i,7,"counter"}
!EndTestCase

!TestCase{next_list}
  t$="":m=2
  For i=1 To m
    Defer db_run{Str$(i)}
    For j=7 To m+6
      Defer db_run{Str$(j)}
  Next j,i
  !CheckStrEq{t$,"781782","order"}
!EndTestCase

!TestCase{while_pass}
  t$="":n=0
  While n<3
    n+1
    Defer db_run{Str$(n)}
    t$=t$+"."
  Wend
  !CheckStrEq{t$,".1.2.3","order"}
!EndTestCase

!TestCase{no_pass}
  t$="":n=5
  While n<3
    Defer db_run{"wrong"}
  Wend
  t$=t$+"."
  !CheckStrEq{t$,".","order"}
!EndTestCase

!TestCase{repeat_until}               ; the condition is outside the pass
  t$="":n=0
  Repeat
    n+1
    Defer db_run{Str$(n)}
  Until db_dots{6}
  !CheckStrEq{t$,"1.2.3.","order"}
!EndTestCase

!TestCase{repeat_forever}
  t$="":n=0
  Repeat
    n+1
    Defer db_run{Str$(n)}
    If n=3 Then Goto rf_out
    t$=t$+"."
  Forever
.rf_out
  t$=t$+"/"
  !CheckStrEq{t$,".1.23/","order"}
!EndTestCase

!TestCase{block_in_pass}              ; only in a block inside the loop
  t$=""
  For i=1 To 3
    If i<>2
      Defer db_run{Str$(i)}
      t$=t$+"."
    EndIf
    t$=t$+","
  Next
  !CheckStrEq{t$,".1,,.3,","order"}
!EndTestCase

!TestCase{reverse}
  t$=""
  If 1
    Defer db_run{"A"}
    Defer db_run{"B"}
    Defer db_run{"C"}
    t$=t$+"."
  EndIf
  !CheckStrEq{t$,".CBA","order"}
!EndTestCase

!TestCase{reached_again}
  t$="":n=0
  If 1
.ra_again
    Defer db_run{"A"}
    If n Then Goto ra_on
    Defer db_run{"B"}
    n+1
    Goto ra_again
.ra_on
    t$=t$+"."
  EndIf
  t$=t$+"/":n=0
  If 1                                ; the only one, and in the middle of three
.rb_again
    Defer db_run{"1"}
    Defer db_run{"2"}
    n+1
    If n<3 Then Goto rb_again
    Defer db_run{"3"}
    n+1
    If n<6 Then Goto rb_again
  EndIf
  !CheckStrEq{t$,".BA/321","order"}
!EndTestCase

!TestCase{handler_and_defers}         ; ClrErr, a second and an empty SetErr
  t$="":h=0
  If 1
    Defer db_run{"A"}
    SetErr
      h+1
    End SetErr
    Defer db_run{"B"}
    ClrErr
    t$=t$+"."
    Defer db_run{"C"}
    SetErr
      h+1
    End SetErr
    t$=t$+"."
    SetErr
      h+1
    End SetErr
    Defer db_run{"D"}
    SetErr
    End SetErr
    t$=t$+"."
  EndIf
  t$=t$+"/"
  !CheckStrEq{t$,"...DCBA/","order"}
  !CheckEq{h,0,"handler"}
!EndTestCase

!TestCase{below_handler}              ; reached again below the handler of the block
  t$="":n=0
  For i=1 To 2
    SetErr
      t$=t$+"wrong"
    End SetErr
    n=0
.bh_again
    Defer db_run{"A"}
    Defer db_run{Str$(i)}
    n+1
    If n<3 Then Goto bh_again
    t$=t$+"."
  Next
  !CheckStrEq{t$,".1A.2A","order"}
!EndTestCase

!TestCase{in_handler}                 ; it belongs to the block of the SetErr
  t$="":m=0
  If 1
    SetErr
      Defer db_run{"A"}
      t$=t$+"h"
      Goto ih_on
    End SetErr
    Defer db_run{"B"}
    MOVEQ #0,d0:TRAP #0
    t$=t$+"wrong"
.ih_on
    t$=t$+"."
  EndIf
  t$=t$+"/"
  !CheckStrEq{t$,"h.AB/","order"}
!EndTestCase

!TestCase{pass_goes_on}               ; the handler of the pass goes on in it
  t$=""
  For i=1 To 3
    Defer db_run{Str$(i)}
    SetErr
      t$=t$+"h"
      Goto pg_on
    End SetErr
    If i=2
      MOVEQ #0,d0:TRAP #0
      t$=t$+"wrong"
    EndIf
.pg_on
    t$=t$+"."
  Next
  !CheckStrEq{t$,".1h.2.3","order"}
!EndTestCase

!TestCase{many}                       ; more than the library has room for
  t$=""
  For i=0 To 9
    If i<10
      Defer db_run{"a"}
      Defer db_run{"b"}
      Defer db_run{"c"}
      Defer db_run{"d"}
      SetErr
        t$=t$+"wrong"
      End SetErr
      Defer db_run{"e"}
      Defer db_run{"f"}
      Defer db_run{"g"}
      Defer db_run{"h"}
      If i<9
        Defer db_run{"i"}
        Defer db_run{"j"}
        If i=0 Then t$=t$+"."
      EndIf
      Defer db_run{"k"}
    EndIf
    If i=0 Then s$=t$
  Next
  !CheckStrEq{s$,".jikhgfedcba","order"}
  !CheckEq{Len(t$),109,"each_once"}
!EndTestCase
