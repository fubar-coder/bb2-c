; seterr-calls-check (OpenSpec change seterr-scope, #1466) - the check of
; Return and Pop Gosub in a program in which a call can register a handler:
; with anything left on the stack since the Gosub both raise "Return without
; Gosub" (libs/seterrlib recret, recpop).
; Correct: the handler of the call takes the error, and its Return goes on
; behind the Gosub.
DEFTYPE .l
Macro sp                              ; !sp{v}: v = the stack pointer
  MOVE.l a7,d0:PutReg d0,`1
End Macro

!TestCase{return_check}
  a=0:back=0:msg=0
  Goto rt_go
.rt_sub
  !sp{s}
  SetErr
    PutReg d0,msg
    !sp{v}
    a+1
    If a>1
      End
    EndIf
    Return
  End SetErr
  CLR.l -(a7)
  Return
.rt_go
  !sp{sp0}
  Gosub rt_sub
  back+1
  !sp{sp1}
  ClrErr
  !CheckEq{a,1,"handler"}
  !CheckEq{v-s,0,"stack"}
  !CheckStrEq{Peek$(msg),"Return without Gosub","message"}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase

!TestCase{pop_check}
  a=0:back=0:msg=0
  Goto pc_go
.pc_sub
  !sp{s}
  SetErr
    PutReg d0,msg
    !sp{v}
    a+1
    If a>1
      End
    EndIf
    Return
  End SetErr
  CLR.l -(a7)
  Pop Gosub
  back+100
.pc_go
  !sp{sp0}
  Gosub pc_sub
  back+1
  !sp{sp1}
  ClrErr
  !CheckEq{a,1,"handler"}
  !CheckEq{v-s,0,"stack"}
  !CheckStrEq{Peek$(msg),"Return without Gosub","message"}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase

!TestCase{return_check_for}           ; the subroutine in the text of the For that calls it
  a=0:back=0:msg=0:lim=1
  !sp{sp0}
  For i=1 To lim
    Gosub rf_sub
    back+1
    Goto rf_next
.rf_sub
    !sp{s}
    SetErr
      PutReg d0,msg
      !sp{v}
      a+1
      If a>1
        End
      EndIf
      Return
    End SetErr
    CLR.l -(a7)
    Return
.rf_next
  Next
  !sp{sp1}
  ClrErr
  !CheckEq{a,1,"handler"}
  !CheckEq{v-s,0,"stack"}
  !CheckStrEq{Peek$(msg),"Return without Gosub","message"}
  !CheckEq{back,1,"behind_the_gosub"}
  !CheckEq{sp1-sp0,0,"stack_behind"}
!EndTestCase
