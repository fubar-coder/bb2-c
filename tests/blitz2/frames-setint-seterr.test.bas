; frames-setint-seterr (#1439) - with runtime error checking a SetInt routine
; runs with a frame of its own (saved A4 0, empty lists of Gosubs and of
; open For loops) and a SetErr handler starts with the A4 and the heads of
; the two lists that SetErr was executed with.  The head is read with
; MOVE.l -4(a4),d0:PutReg d0,v; the cases *_loops_head write a mark to the
; main program's head of the loops, -8(a4).  The vertical blank interrupt (level 5) runs the routine while the
; main program waits three Gosubs deep (the wait ends after 10 interrupts
; or 400 frames); the case stops the interrupt before it reads the results.
; Frames and entries are read while they exist: behind the return the next
; call overwrites them.
DEFTYPE .l

Function.l listlen{h}                 ; the entries of the list from head h
  n=0
  While h<>0 AND n<50 AND (h AND 1)=0
    n+1
    h=Peek.l(h)
  Wend
  Function Return n
End Function

Statement int_stat{}                  ; called by the routine
  Shared icall,ish
  icall+1
  MOVE.l -4(a4),d0 : PutReg d0,ish
End Statement

Statement fail_deep{x}                ; a procedure with a frame of its own
  Shared fh,fa
  PutReg a4,fa
  MOVE.l -4(a4),d0 : PutReg d0,fh
  MOVE.l #0,d0 : TRAP #0
End Statement

Statement fail_wrap{x}
  fail_deep{x}
End Statement

!TestCase{setint_gosub}
  Goto si_go
.si_m1
  Gosub si_m2
  Return
.si_m2
  Gosub si_m3
  Return
.si_m3
  PutReg a4,ma0
  MOVE.l -4(a4),d0 : PutReg d0,mh0
  e1=Peek.l(mh0) : e1r=Peek.l(mh0-4)
  e2=Peek.l(e1) : e2r=Peek.l(e1-4)
  e3=Peek.l(e2) : e3r=Peek.l(e2-4)
  i=0
  While ic<10 AND i<400
    VWait
    i+1
  Wend
  ClrInt 5
  PutReg a4,ma1
  MOVE.l -4(a4),d0 : PutReg d0,mh1
  mlen=listlen{mh0}
  p1=Peek.l(mh0) : p1r=Peek.l(mh0-4)
  p2=Peek.l(e1) : p2r=Peek.l(e1-4)
  p3=Peek.l(e2) : p3r=Peek.l(e2-4)
  Return
.si_go
  ic=0:iback=0:igos=0:icall=0:ih0=-1:ih1=-1:ish=-1:ilen=0:ia4=0:reach=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  PutReg a4,root
  base=listlen{hd0}
  SetInt 5
    ic+1
    PutReg a4,ia4
    MOVE.l -4(a4),d0 : PutReg d0,ih0
    iw=ia4 : iwn=0
    While iw<>0 AND iwn<10 AND (iw AND 1)=0
      If iw=root Then reach=1
      iwn+1
      iw=Peek.l(iw)
    Wend
    Gosub si_isub
    iback+1
    int_stat{}
    Goto si_iend
.si_isub
    MOVE.l -4(a4),d0 : PutReg d0,ih1
    ilen=listlen{ih1}
    igos+1
    Return
.si_iend
  End SetInt
  Gosub si_m1
  ClrInt 5
  !Check{ic>=10,"interrupts"}
  !CheckEq{mlen,base+3,"main_list"}
  !CheckEq{ma1,ma0,"main_a4"}
  !CheckEq{mh1,mh0,"main_head"}
  !CheckEq{p1,e1,"main_entry_1"}
  !CheckEq{p1r,e1r,"main_return_1"}
  !CheckEq{p2,e2,"main_entry_2"}
  !CheckEq{p2r,e2r,"main_return_2"}
  !CheckEq{p3,e3,"main_entry_3"}
  !CheckEq{p3r,e3r,"main_return_3"}
  !CheckEq{ih0,0,"routine_list_empty"}
  !CheckEq{ilen,1,"routine_gosub_entry"}
  !CheckEq{iback,igos,"gosub_returned"}
  !CheckEq{icall,iback,"statement_called"}
  !CheckEq{ish,0,"statement_list_empty"}
  !Check{ia4<>ma0,"routine_own_frame"}
  !CheckEq{reach,0,"routine_frame_apart"}
!EndTestCase

!TestCase{seterr_nested_procedure}
  Goto se_go
.se_one                               ; the subroutine with the SetErr
  PutReg a4,sa
  MOVE.l -4(a4),d0 : PutReg d0,sh
  SetErr
    PutReg a4,ha
    MOVE.l -4(a4),d0 : PutReg d0,hh
    herr+1
    Gosub se_hsub
    Goto se_after
  End SetErr
  If herr=0 Then Gosub se_two
.se_after
  ClrErr
  MOVE.l -4(a4),d0 : PutReg d0,eh
  Return
.se_hsub
  hsub+1
  Return
.se_two
  Gosub se_three
  Return
.se_three
  fail_wrap{1}
  Return
.se_go
  herr=0:hsub=0:fa=0:fh=-1
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  Gosub se_one
  MOVE.l a7,d0 : PutReg d0,sp1
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  PutReg a4,a41
  GetReg d0,sp0 : MOVE.l d0,a7
  !Check{fa<>0,"error_in_procedure"}
  !CheckEq{fh,0,"procedure_list_empty"}
  !CheckEq{herr,1,"handler_ran"}
  !CheckEq{hsub,1,"gosub_in_handler"}
  !CheckEq{ha,sa,"handler_a4"}
  !CheckEq{hh,sh,"handler_head"}
  !CheckEq{eh,sh,"head_after_handler"}
  !CheckEq{hd1,hd0,"list_after_return"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,sa,"a4_after_return"}
!EndTestCase

!TestCase{seterr_nested_main}         ; the error is a TRAP in a subroutine
  Goto sm_go
.sm_one
  PutReg a4,sa
  MOVE.l -4(a4),d0 : PutReg d0,sh
  SetErr
    PutReg a4,ha
    MOVE.l -4(a4),d0 : PutReg d0,hh
    herr+1
    Gosub sm_hsub
    Goto sm_after
  End SetErr
  If herr=0 Then Gosub sm_two
.sm_after
  ClrErr
  MOVE.l -4(a4),d0 : PutReg d0,eh
  Return
.sm_hsub
  hsub+1
  Return
.sm_two
  Gosub sm_three
  Return
.sm_three
  MOVE.l -4(a4),d0 : PutReg d0,fh
  flen=listlen{fh} : slen=listlen{sh}
  MOVE.l #0,d0 : TRAP #0
  Return
.sm_go
  herr=0:hsub=0:fh=-1
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  Gosub sm_one
  MOVE.l a7,d0 : PutReg d0,sp1
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{flen,slen+2,"error_two_deeper"}
  !CheckEq{herr,1,"handler_ran"}
  !CheckEq{hsub,1,"gosub_in_handler"}
  !CheckEq{hh,sh,"handler_head"}
  !CheckEq{eh,sh,"head_after_handler"}
  !CheckEq{hd1,hd0,"list_after_return"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{setint_loops_head}
  MOVE.l -8(a4),d0 : PutReg d0,keep
  ic=0:lh=-1
  MOVE.l #$1234,-8(a4)
  SetInt 5
    MOVE.l -8(a4),d0 : PutReg d0,lh
    ic+1
  End SetInt
  VWait 5
  ClrInt 5
  MOVE.l -8(a4),d0 : PutReg d0,mh
  GetReg d0,keep : MOVE.l d0,-8(a4)
  !Check{ic>0,"interrupts"}
  !CheckEq{lh,0,"routine_list_empty"}
  !CheckEq{mh,$1234,"main_head"}
!EndTestCase

!TestCase{seterr_loops_head}
  Goto sl_go
.sl_sub
  MOVE.l #$5678,-8(a4)
  fail_wrap{1}
  Return
.sl_go
  MOVE.l -8(a4),d0 : PutReg d0,keep
  herr=0:lh=-1
  MOVE.l #$1234,-8(a4)
  SetErr
    MOVE.l -8(a4),d0 : PutReg d0,lh
    herr+1
    Goto sl_after
  End SetErr
  If herr=0 Then Gosub sl_sub
.sl_after
  ClrErr
  MOVE.l -8(a4),d0 : PutReg d0,mh
  GetReg d0,keep : MOVE.l d0,-8(a4)
  !CheckEq{herr,1,"handler_ran"}
  !CheckEq{lh,$1234,"handler_head"}
  !CheckEq{mh,$1234,"head_after_handler"}
!EndTestCase
