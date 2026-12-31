; seterr-setint-calls (OpenSpec change seterr-scope, #1466) - a vertical
; blank routine that calls subroutines with handlers, blocks, ClrErr,
; Pop Gosub and Return while the main program registers handlers in ten
; nested calls, returns and takes errors.  The handlers belong to the
; interrupted program: on the system stack no operation touches them
; (libs/seterrlib).  On Kickstart 1.3 that stack lies above the program's,
; on 3.1 below it.  (One SetErr or ClrErr at a time: seterr-setint.)
; Correct: every error starts the handler of the innermost call that has one
; with the stack of its SetErr, all calls return, and at the end the first
; handler is still there.
DEFTYPE .l
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro

!TestCase{handlers_kept}
  Dim sp(20)
  Goto ic_go
.ic_sub                               ; the routine's subroutine
  SetErr
    hit+1
    Return
  End SetErr
  For q=1 To 2
    SetErr
      hit+1
    End SetErr
    Gosub ic_inner
  Next
  Gosub ic_pop
.ic_popped
  If errs=0 Then Goto ic_fail
.ic_failed
  ClrErr
  Return
  SetErr                              ; not reached
.ic_fail
    ErrFail                           ; before the first error: nothing
    Goto ic_failed
  End SetErr
.ic_inner
  SetErr
    hit+1
    Return
  End SetErr
  ClrErr
  Return
.ic_pop
  SetErr
    hit+1
    Return
  End SetErr
  Pop Gosub
  Goto ic_popped

.mn_sub                               ; ten calls, an error in the last one
  lvl+1                               ; in front of its SetErr
  !sp{s}
  sp(lvl)=s
  If lvl=10
    If ic>=10
      errs+1
      MOVE.l #0,d0:TRAP #0
      bad+1
    EndIf
  EndIf
  SetErr
    lvl-1
    !sp{s}
    If s<>sp(lvl) Then bad+1
    took+1
    lvl-1
    Return
  End SetErr
  If k
    SetErr
      bad+1
      End
    End SetErr
  EndIf
  If lvl<10
    Gosub mn_sub
    !sp{s}
    If s<>sp(lvl) Then bad+1
  EndIf
  lvl-1
  Return

.ic_go
  k=1:ic=0:iback=0:hit=0:bad=0:took=0:errs=0:a=0:v=0
  !sp{sp0}
  SetErr
    !sp{v}
    a+1
    Goto ic_on
  End SetErr
  SetInt 5
    ic+1
    Gosub ic_sub
    iback+1
  End SetInt
  While ic<150
    lvl=0
    Gosub mn_sub
    If lvl<>0 Then bad+1
    If took<>errs Then bad+1
  Wend
  MOVE.l #0,d0:TRAP #0
  bad+100
.ic_on
  ClrInt 5
  ClrErr
  !Check{ic>=150,"interrupts"}
  !Check{errs>0,"errors"}
  !CheckEq{iback,ic,"routine_returned"}
  !CheckEq{hit,0,"routine_handlers"}
  !CheckEq{bad,0,"calls"}
  !CheckEq{took,errs,"taken"}
  !CheckEq{a,1,"first_handler"}
  !CheckEq{v-sp0,0,"stack"}
!EndTestCase
