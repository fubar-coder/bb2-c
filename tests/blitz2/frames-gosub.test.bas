; frames-gosub (#1439) - with runtime error checking every invocation has a
; frame (LINK on A4): (a4) the caller's A4, 4(a4) the return address,
; -4(a4) the head of the list of active Gosubs of the invocation (0 = none),
; -8(a4) the head of the list of its open For loops (#1440, 0 = none).
; An entry of the list is a long holding the previous head, with the Gosub's
; return address in the long below it.  The main program's frame has (a4) = 0.
; A case is run by a Gosub of the driver, so the main program's list already
; holds an entry when a case starts: the cases measure against it (h0, base).
; The head is read with MOVE.l -4(a4),d0:PutReg d0,v (PutReg a7 would give
; a7-60, so the stack pointer goes through d0).  Frames and entries are read
; while they exist: behind the return the next call overwrites them.
; Return without Gosub and Pop Gosub without Gosub end the program: one case
; each (with something on the stack where the main program's list has the
; driver's entry).
DEFTYPE .l

Function.l listlen{h}                 ; the entries of the list from head h
  n=0
  While h<>0 AND n<50 AND (h AND 1)=0
    n+1
    h=Peek.l(h)
  Wend
  Function Return n
End Function

Statement frame3{}
  Shared f1,f2,f3,h3,s1,s2,s3,sroot,ret1,head1,walked,root,l1,l3,lroot
  PutReg a4,f3
  MOVE.l -4(a4),d0 : PutReg d0,h3
  MOVE.l -8(a4),d0 : PutReg d0,l3
  l1=Peek.l(f1-8) : lroot=Peek.l(root-8)
  s3=Peek.l(f3) : s2=Peek.l(f2) : s1=Peek.l(f1) : sroot=Peek.l(root)
  ret1=Peek.l(f1+4) : head1=Peek.l(f1-4)
  a=f3
  While a<>0 AND walked<10 AND (a AND 1)=0
    walked+1
    a=Peek.l(a)
  Wend
End Statement

Statement frame2{}
  Shared f2,h2
  PutReg a4,f2
  MOVE.l -4(a4),d0 : PutReg d0,h2
  frame3{}
End Statement

Statement frame1{}
  Shared f1,h1
  PutReg a4,f1
  MOVE.l -4(a4),d0 : PutReg d0,h1
  frame2{}
End Statement

Function.l rec3{n}
  Shared hd,bad
  MOVE.l -4(a4),d0 : PutReg d0,hd
  If hd<>0 Then bad+1                 ; an invocation starts with an empty list
  r=n
  Gosub r3_sub
  MOVE.l -4(a4),d0 : PutReg d0,hd
  If hd<>0 Then bad+10                ; and ends with one
  Function Return r
.r3_sub
  MOVE.l -4(a4),d0 : PutReg d0,hd
  mine=hd
  If listlen{hd}<>1 Then bad+100      ; the entry of this Gosub only
  If n>0 Then r=r+rec3{n-1}
  MOVE.l -4(a4),d0 : PutReg d0,hd
  If hd<>mine Then bad+1000           ; its list is unchanged by the call
  Return
End Function

Statement badreturn{}
  Return
End Statement

Statement badpop{}
  Pop Gosub
End Statement

!TestCase{walk_to_top}                ; three procedures deep
  PutReg a4,root
  f1=0:f2=0:f3=0:h1=-1:h2=-1:h3=-1
  walked=0:ret1=0:head1=-1:l1=-1:l3=-1:lroot=-1
  frame1{}
  !CheckEq{s3,f2,"saved_a4_3"}
  !CheckEq{s2,f1,"saved_a4_2"}
  !CheckEq{s1,root,"saved_a4_1"}
  !CheckEq{sroot,0,"saved_a4_root"}
  !CheckEq{walked,4,"frames_walked"}
  !CheckEq{h1,0,"head_1"}
  !CheckEq{h2,0,"head_2"}
  !CheckEq{h3,0,"head_3"}
  !Check{ret1<>0,"return_address"}
  !CheckEq{head1,0,"head_in_frame"}
  !CheckEq{l3,0,"loops_3"}
  !CheckEq{l1,0,"loops_1"}
  !CheckEq{lroot,0,"loops_root"}
!EndTestCase

!TestCase{recursion_gosub}
  bad=0
  v=rec3{3}
  !CheckEq{v,6,"sum"}
  !CheckEq{bad,0,"lists"}
!EndTestCase

!TestCase{nested_gosubs}
  Goto ns_go
.ns_one
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  Gosub ns_two
.ns_back2
  Return
.ns_two
  MOVE.l -4(a4),d0 : PutReg d0,hd2
  cnt1=listlen{hd1} : cnt2=listlen{hd2}
  prev2=Peek.l(hd2) : prev1=Peek.l(hd1)
  ret2=Peek.l(hd2-4) : ret1=Peek.l(hd1-4)
  Return
.ns_go
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  base=listlen{hd0}
  Gosub ns_one
.ns_back1
  MOVE.l -4(a4),d0 : PutReg d0,hd3
  LEA ns_back1(pc),a0 : PutReg a0,ad1
  LEA ns_back2(pc),a0 : PutReg a0,ad2
  !CheckEq{cnt1,base+1,"one_entry_more"}
  !CheckEq{cnt2,base+2,"two_entries_more"}
  !CheckEq{prev2,hd1,"newest_first"}
  !CheckEq{prev1,hd0,"previous_head"}
  !CheckEq{ret1,ad1,"return_address_1"}
  !CheckEq{ret2,ad2,"return_address_2"}
  !CheckEq{hd3,hd0,"list_after"}
!EndTestCase

!TestCase{shared_label}               ; Gosub, Goto and falling through
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  base=listlen{hd0}
  dg=-1:dgo=-1:dfall=-1
  md=1
  Gosub sl_code
  md=2
  Goto sl_code
.sl_after_goto
  md=3
.sl_code
  MOVE.l -4(a4),d0 : PutReg d0,hd
  If md=1 Then dg=listlen{hd} : Return
  If md=2 Then dgo=listlen{hd} : Goto sl_after_goto
  dfall=listlen{hd}
  !CheckEq{dg,base+1,"during_gosub"}
  !CheckEq{dgo,base,"during_goto"}
  !CheckEq{dfall,base,"falling_through"}
  !CheckEq{hd,hd0,"list_after"}
!EndTestCase

!TestCase{ongosub_match}
  Goto om_go
.om_a
  ia+1
  Return
.om_b
  MOVE.l -4(a4),d0 : PutReg d0,hdin
  lin=listlen{hdin}
  ib+1
  Return
.om_go
  ia=0:ib=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  base=listlen{hd0}
  MOVE.l a7,d0 : PutReg d0,sp0
  k=2
  On k Gosub om_a,om_b
  MOVE.l a7,d0 : PutReg d0,sp1
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{ia,0,"first_not_taken"}
  !CheckEq{ib,1,"second_taken"}
  !CheckEq{lin,base+1,"entry_in_subroutine"}
  !CheckEq{hd1,hd0,"list_after"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{ongosub_no_match}           ; the stack and the head stay
  Goto on_go
.on_a
  ia+1
  Return
.on_b
  ib+1
  Return
.on_go
  ia=0:ib=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  k=0
  On k Gosub on_a,on_b
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  MOVE.l a7,d0 : PutReg d0,sp1
  k=3
  On k Gosub on_a,on_b
  MOVE.l -4(a4),d0 : PutReg d0,hd2
  MOVE.l a7,d0 : PutReg d0,sp2
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{ia+ib,0,"nothing_called"}
  !CheckEq{hd1,hd0,"head_k0"}
  !CheckEq{sp1-sp0,0,"stack_k0"}
  !CheckEq{hd2,hd0,"head_k3"}
  !CheckEq{sp2-sp0,0,"stack_k3"}
!EndTestCase

!TestCase{pop_gosub}                  ; leaving with Goto, an outer Return works
  Goto pg_go
.pg_outer
  MOVE.l -4(a4),d0 : PutReg d0,hdo
  Gosub pg_inner
  hits+100                            ; not reached
.pg_leave
  hits+1
  Return
.pg_inner
  MOVE.l -4(a4),d0 : PutReg d0,hdi
  lo=listlen{hdo} : li=listlen{hdi}
  Pop Gosub
  MOVE.l -4(a4),d0 : PutReg d0,hdp
  Goto pg_leave
.pg_go
  hits=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  Gosub pg_outer
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  MOVE.l a7,d0 : PutReg d0,sp1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{hits,1,"hits"}
  !CheckEq{li,lo+1,"entry_before_pop"}
  !CheckEq{hdp,hdo,"list_after_pop"}
  !CheckEq{hd1,hd0,"list_after_return"}
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase

!TestCase{return_main_item}           ; an item on the stack, no entry
  MOVE.l #0,-(a7)
  !ExpectError{"Return without Gosub"}
  Return
!EndTestCase

!TestCase{return_main_6753}           ; the old marker: word below a return address
  MOVE.w #$6753,-(a7)                 ; where the old check looked
  MOVE.l #0,-(a7)                      ; a return address above it
  !ExpectError{"Return without Gosub"}
  Return
!EndTestCase

!TestCase{pop_gosub_main_item}
  MOVE.l #0,-(a7)
  !ExpectError{"Return without Gosub"}
  Pop Gosub
!EndTestCase

!TestCase{return_procedure}           ; the list of a procedure is empty
  !ExpectError{"Return without Gosub"}
  badreturn{}
!EndTestCase

!TestCase{pop_gosub_procedure}
  !ExpectError{"Return without Gosub"}
  badpop{}
!EndTestCase

!TestCase{return_open_for}
  Goto rf_go
.rf_sub
  For i=1 To 3
    !ExpectError{"Return without Gosub"}
    Return
  Next
  Return
.rf_go
  Gosub rf_sub
!EndTestCase

!TestCase{pop_gosub_open_for}
  Goto pf_go
.pf_sub
  For i=1 To 3
    !ExpectError{"Return without Gosub"}
    Pop Gosub
    Goto pf_end
  Next
  Return
.pf_go
  Gosub pf_sub
.pf_end
!EndTestCase
