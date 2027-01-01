; defer-setint (OpenSpec changes scope-cleanup and defer-block-heads, #1477) - a
; vertical blank routine calls subroutines and a Statement with Defers of their own, in
; blocks, loops, behind a Return, a Pop Gosub and an End Statement, while
; the main program registers and ends Defers in ten nested calls, between
; handlers.  The subroutines find the Defer blocks of the interrupted program: on the
; system stack nothing is registered and nothing ends (libs/seterrlib).  The Statement has
; its Defer block in its frame, so its Defers run.  On
; Kickstart 1.3 that stack lies above the program's, on 3.1 below it.  (At
; every instruction: defer-setint-steps; handlers: seterr-setint-calls.)
; Correct: no statement of the routine's subroutines runs, those of its Statement run
; at each of its ends, each of the main program once.
DEFTYPE .l
Statement ds_int{}                    ; of the routine's subroutines
  Shared ri
  ri+1
End Statement
Statement ds_own{l.l}                 ; of its Statement
  Shared pn,pbad
  pn+1
  If l<>5 Then pbad+1
End Statement
Statement ds_main{l.l}                ; of the main program
  Shared n,lvl,bad
  n+1
  If l<>lvl Then bad+1
End Statement
Statement ds_proc{l.l}
  Shared px
  m=5
  Defer ds_own{m}
  If l
    Defer ds_own{m}
    px+1
    Statement Return
  EndIf
End Statement

!TestCase{chain_kept}
  Goto ic_go
.ic_sub                               ; the routine's subroutine
  Defer ds_int{}
  For q=1 To 2
    Defer ds_int{}
    If q=2
      SetErr
        ri+1
      End SetErr
      Defer ds_int{}
      Gosub ic_inner
      ClrErr
      Defer ds_int{}
    EndIf
  Next
  ds_proc{0}
  ds_proc{1}
  Gosub ic_pop
.ic_popped
  Return
.ic_inner
  Defer ds_int{}
  Return
.ic_pop
  Defer ds_int{}
  Pop Gosub
  Goto ic_popped

.mn_sub                               ; ten calls, five entries in each
  lvl+1
  Defer ds_main{lvl}
  If k
    SetErr
      bad+1
    End SetErr
    Defer ds_main{lvl}
    Defer ds_main{lvl}
  EndIf
  For i=1 To 1
    Defer ds_main{lvl}
  Next
  If lvl<10
    Gosub mn_sub
    lvl-1
  EndIf
  Return

.ic_go
  k=1:ic=0:iback=0:ri=0:px=0:pn=0:pbad=0:n=0:bad=0:rounds=0
  SetInt 5
    ic+1
    Gosub ic_sub
    iback+1
  End SetInt
  lvl=1
  If 1                                ; the block waits for some of them
    Defer ds_main{1}
    While ic<10
    Wend
    early=n
  EndIf
  once=n:n=0
  While ic<150
    lvl=0
    Gosub mn_sub
    If lvl<>1 Then bad+1
    rounds+1
    If n<>rounds*40 Then bad+1
  Wend
  ClrInt 5
  !Check{ic>=150,"interrupts"}
  !CheckEq{iback,ic,"routine_returned"}
  !CheckEq{px,ic,"routine_statement"}
  !CheckEq{pn,ic*3,"statement_defers"}
  !CheckEq{pbad,0,"its_variables"}
  !CheckEq{ri,0,"routine_defers"}
  !CheckEq{early,0,"block_waits"}
  !CheckEq{once,1,"block_end"}
  !CheckEq{bad,0,"calls"}
  !CheckEq{n,rounds*40,"main_defers"}
!EndTestCase
