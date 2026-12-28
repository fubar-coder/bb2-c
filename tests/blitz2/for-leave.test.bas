; for-leave (#1440) - loops in subroutines, procedures and interrupts, and
; the ways out of a loop: Pop For, Goto, Statement Return.  A case that
; leaves a loop measures a7 before the For and behind the exit (through d0:
; PutReg a7 would give a7-60) and puts it back, so a wrong one does not
; disturb the next check.
DEFTYPE .l

Statement for_shared{}                 ; a global counter, local end and step
  Shared g,t
  e=5:s=2
  For g=1 To e Step s:t=t*10+g:Next
End Statement

Statement for_params{i.w,e,s}          ; the parameters as counter, end, step
  Shared t
  For i=i To e Step s:t=t*10+i:Next
End Statement

Function.l for_recursive{n}            ; every invocation has its own loop
  c=0
  For i=1 To n
    e=n:n=0                            ; the end value is that of the For
    c+1+for_recursive{e-1}
    n=e
  Next
  Function Return c
End Function

Statement for_return{x}                ; leaves with two loops open
  Shared t
  For i=1 To 5
    For j.w=1 To x
      t=i*10+j
      If t=23 Then Statement Return
    Next
  Next
  t=-1
End Statement

Function.l for_freturn{x}
  For i=1 To x
    If i=4 Then Function Return i*10
  Next
  Function Return -1
End Function

!TestCase{procedures}
  t=0
  for_shared{}
  !CheckEq{t,135,"shared"}
  !CheckEq{g,7,"shared_after"}
  t=0
  for_params{2,6,2}
  for_params{3,1,-1}
  !CheckEq{t,246321,"parameters"}
  !CheckEq{for_recursive{4},64,"recursion"}
!EndTestCase

!TestCase{return_in_loop}
  MOVE.l a7,d0:PutReg d0,sp0
  for_return{5}
  MOVE.l a7,d0:PutReg d0,sp1
  r=for_freturn{9}
  MOVE.l a7,d0:PutReg d0,sp2
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{t,23,"statement"}
  !CheckEq{sp1-sp0,0,"statement_stack"}
  !CheckEq{r,40,"function"}
  !CheckEq{sp2-sp0,0,"function_stack"}
!EndTestCase

!TestCase{gosub_recursion}             ; the same loop entered again
  Dim ks(5),ns(5)
  Goto gr_go
.gr_sub
  d+1
  For k=1 To n
    o$=o$+Chr$(48+n)
    If d<3
      ks(d)=k:ns(d)=n
      n-1
      Gosub gr_sub
      k=ks(d):n=ns(d)
    EndIf
  Next
  d-1
  Return
.gr_go
  o$="":d=0:n=3
  MOVE.l a7,d0:PutReg d0,sp0
  Gosub gr_sub
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckStrEq{o$,"321213212132121","passes"}
  !CheckEq{d,0,"depth"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for}                     ; every type, constant and variable values
  MOVE.l a7,d0:PutReg d0,sp0
  e=5:s=1
  For b.b=1 To 5
    If b=3 Then Pop For:Goto po_1
  Next
.po_1
  MOVE.l a7,d0:PutReg d0,sp1
  For w.w=1 To e
    If w=3 Then Pop For:Goto po_2
  Next
.po_2
  MOVE.l a7,d0:PutReg d0,sp2
  For l=1 To e Step s
    If l=3 Then Pop For:Goto po_3
  Next
.po_3
  MOVE.l a7,d0:PutReg d0,sp3
  For q.q=1 To 5 Step s
    If q=3 Then Pop For:Goto po_4
  Next
.po_4
  MOVE.l a7,d0:PutReg d0,sp4
  For f.f=1 To e
    If f=3 Then Pop For:Goto po_5
  Next
.po_5
  MOVE.l a7,d0:PutReg d0,sp5
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{b+w+l+q+f,15,"counters"}
  !CheckEq{sp1-sp0,0,"byte"}
  !CheckEq{sp2-sp0,0,"word"}
  !CheckEq{sp3-sp0,0,"long"}
  !CheckEq{sp4-sp0,0,"quick"}
  !CheckEq{sp5-sp0,0,"float"}
!EndTestCase

!TestCase{pop_for_blocks}              ; three blocks of one loop, Pop For in each
  Dim px(3),ps(3)
  MOVE.l a7,d0:PutReg d0,sp0
  For m=1 To 3
    For i=1 To 9
      If i=2 AND m=1
        Pop For
        Goto pb_out
      EndIf
      If i=4 AND m=2
        Pop For
        Goto pb_out
      EndIf
      If i=6
        Pop For
        Goto pb_out
      EndIf
    Next
.pb_out
    px(m)=i
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{px(1)*100+px(2)*10+px(3),246,"counters"}
  !CheckEq{m,4,"outer_loop"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for_two}                 ; two loops of the same size
  MOVE.l a7,d0:PutReg d0,sp0
  For i=1 To 5
    For j=1 To 5
      If i=2 AND j=3 Then Pop For:Pop For:Goto pt_out
    Next
  Next
.pt_out
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{i*10+j,23,"counters"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{pop_for_return}
  Goto pr_go
.pr_sub
  For i=1 To 9
    If i=n Then Pop For:Return
  Next
  i=0
  Return
.pr_go
  MOVE.l a7,d0:PutReg d0,sp0
  n=4:Gosub pr_sub
  r=i
  n=20:Gosub pr_sub
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{r,4,"left"}
  !CheckEq{i,0,"ended"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{out_and_back}                ; Goto out of the loop and into it again
  Goto ob_go
.ob_out
  t=t*10+9
  Goto ob_back
.ob_go
  t=0:e=3
  MOVE.l a7,d0:PutReg d0,sp0
  For i=1 To 3
    If i=2 Then Goto ob_out
.ob_back
    t=t*10+i
  Next
  For w.w=1 To e
    If w=2 Then Goto ob_out2
.ob_back2
    t=t*10+w
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{t,19231823,"passes"}
  !CheckEq{sp1-sp0,0,"stack"}
  Goto ob_end
.ob_out2
  t=t*10+8
  Goto ob_back2
.ob_end
!EndTestCase

!TestCase{goto_for}                    ; a jump to the For of another loop
  MOVE.l a7,d0:PutReg d0,sp0
  t=0
  For i=1 To 5
    If i=2 Then Pop For:Goto gf_for
  Next
.gf_for:For j=1 To 3
    t=t*10+j
  Next
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{t,123,"passes"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{gosub_into_body}             ; subroutines in a loop's body
  t=0
  For m=1 To 3
    On m Gosub gb_in,gb_out
  Next
  Goto gb_end
.gb_out
  t+100
  Return
  For i=1 To 2
.gb_in
    t+1
    Return
  Next
.gb_end
  !CheckEq{t,101,"called"}
!EndTestCase

!TestCase{registers}                   ; a pointer in a register over the passes
  n=3:e=9
  Goto rg_go
  Even
.rg_data
  Dc.l 5,6,7,8
.rg_go
  MOVEQ #11,d2:MOVEQ #17,d7
  LEA rg_data(pc),a0:MOVE.l a0,a1:MOVE.l a0,a3
  For i=1 To n
    ADD.l (a0)+,d2
    ADDQ.l #8,a1
  Next
  SUB.l a3,a0:SUB.l a3,a1
  PutReg a0,r0
  PutReg a1,r1
  PutReg d2,r2
  PutReg d7,r7
  !CheckEq{r2,29,"d2"}
  !CheckEq{r7,17,"d7"}
  !CheckEq{r0,12,"a0"}
  !CheckEq{r1,24,"a1"}
!EndTestCase

!TestCase{pop_for_registers}           ; Pop For keeps all of them
  n=3
  For i=1 To n
    MOVEQ #1,d0:MOVEQ #2,d1:MOVE.l #3,a0:MOVE.l #4,a1:MOVE.l #5,a2
    Pop For
    MOVEM.l d0-d1/a0-a2,-(a7)
    MOVE.l (a7)+,d2:PutReg d2,r0
    MOVE.l (a7)+,d2:PutReg d2,r1
    MOVE.l (a7)+,d2:PutReg d2,r2
    MOVE.l (a7)+,d2:PutReg d2,r3
    MOVE.l (a7)+,d2:PutReg d2,r4
    Goto rp_out
  Next
.rp_out
  !CheckEq{r0,1,"d0"}
  !CheckEq{r1,2,"d1"}
  !CheckEq{r2,3,"a0"}
  !CheckEq{r3,4,"a1"}
  !CheckEq{r4,5,"a2"}
!EndTestCase

!TestCase{setint_loops}                ; loops in the routine and the main program
  ic=0:ibad=0:c=0:e=40
  SetInt 5
    it=0
    For ii.w=1 To 3
      For ij=5 To 1 Step -2
        it+1
      Next
    Next
    If it<>9 Then ibad+1
    ic+1
  End SetInt
  For i=1 To e
    For jw.w=20 To 1 Step -1
      For q.q=0 To 2 Step 0.5
        c+1
      Next
    Next
    If i=20 Then VWait 3
  Next
  VWait 3
  ClrInt 5
  !Check{ic>3,"interrupts"}
  !CheckEq{ibad,0,"routine"}
  !CheckEq{c,4000,"main"}
!EndTestCase
