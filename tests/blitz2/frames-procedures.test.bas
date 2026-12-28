; frames-procedures (#1439) - with runtime error checking every procedure has
; a frame (LINK on A4, -4(a4) the head of its list of Gosubs, -8(a4) that
; of its list of open For loops), with or without parameters and locals.  Statement Return and Function Return inside
; a subroutine of the procedure leave with the stack balanced and the
; caller's A4 and list as before; a procedure that removes its frame itself
; (UNLK a4, own RTS) and assembler that saves A4 work as before.  Every case
; measures a7 (through d0: PutReg a7 would give a7-60), the caller's A4 and
; the head of the list of the main program around the call, and puts a7
; back, so a wrong one does not disturb the next check.
DEFTYPE .l

Statement ret_np{}                    ; without parameters and locals
  Shared hits
  hits+1
  Gosub rnp_sub
  hits+100                            ; not reached
  Statement Return
.rnp_sub
  hits+10
  Statement Return
End Statement

Statement ret_p{a,b}                  ; parameters and a local
  Shared sum
  c=a+b
  Gosub rp_sub
  sum=-1                              ; not reached
  Statement Return
.rp_sub
  sum=c
  Statement Return
End Statement

Statement ret_deep{a}                 ; two entries on the stack at the Return
  Shared hits
  Gosub rd_one
  hits+100                            ; not reached
  Statement Return
.rd_one
  hits+a
  Gosub rd_two
  hits+100                            ; not reached
  Return
.rd_two
  hits+a*10
  Statement Return
End Statement

Statement ret_s{s$,t$}                ; string parameters and a string local
  Shared res$
  u$=s$+t$
  Gosub rs_sub
  res$="not reached"
  Statement Return
.rs_sub
  res$=u$+"/"+t$+"/"+s$
  Statement Return
End Statement

Function.l fn_np{}
  Shared hits
  hits+1
  Gosub fnp_sub
  Function Return -1                  ; not reached
.fnp_sub
  hits+10
  Function Return 42
End Function

Function.l fn_p{a,b}
  c=a*b
  Gosub fp_sub
  Function Return -1                  ; not reached
.fp_sub
  Function Return c+1
End Function

Function$ fn_s{s$}
  u$=s$+"!"
  Gosub fs_sub
  Function Return "not reached"
.fs_sub
  Function Return u$+s$
End Function

Function$ fn_snp{}                    ; a string result without parameters
  Gosub fsn_one
  Function Return "not reached"
.fsn_one
  Gosub fsn_two
  Function Return "not reached"
.fsn_two
  Function Return "result"
End Function

Statement own_rts{a}                  ; the frame is removed by the procedure
  Shared v
  UNLK a4
  PutReg d0,v
  RTS
End Statement

Statement own_rts_two{a,b}
  Shared v,w
  UNLK a4
  PutReg d0,v
  PutReg d1,w
  RTS
End Statement

Statement asm_a4{a}                   ; assembler that saves A4 in a procedure
  Shared v
  c=a+1
  MOVE.l a4,-(a7)
  MOVE.l #$12345678,a4
  MOVE.l (a7)+,a4
  Gosub aa_sub
  v=c+d
  Statement Return
.aa_sub
  d=a*2
  Return
End Statement

Statement own_rts_noparams{}           ; the frame is there without parameters too
  Shared seen
  seen+1
  UNLK a4
  RTS
End Statement

Statement asmexit_noparams{}
  Shared seen
  seen+10
  AsmExit
End Statement

Statement heads_locals{a.b,b,s$}       ; the locals lie below the two heads
  Shared l0,l1,h1,sum,res$
  MOVE.l -8(a4),d0 : PutReg d0,l0
  Dim v(3)
  c.b=-1:d.w=-1:e=-1:f.q=-1:u$=s$+"!"
  v(0)=-1:v(3)=-1
  MOVE.l -8(a4),d0 : PutReg d0,l1
  MOVE.l -4(a4),d0 : PutReg d0,h1
  sum=a+b+c+d+e+f+v(0)+v(3)
  res$=u$+s$
End Statement

!TestCase{heads_and_locals}
  l0=-1:l1=-1:h1=-1
  heads_locals{-1,-1,"ab"}
  !CheckEq{l0,0,"loops_at_start"}
  !CheckEq{l1,0,"loops"}
  !CheckEq{h1,0,"gosubs"}
  !CheckEq{sum,-8,"locals"}
  !CheckStrEq{res$,"ab!ab","strings"}
!EndTestCase

!TestCase{statement_return_noparams}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  ret_np{}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{hits,11,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{statement_return_params}
  sum=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  ret_p{30,12}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{sum,42,"sum"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{statement_return_two_entries}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  ret_deep{3}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{hits,33,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{statement_return_strings}
  a$="ab"
  b$="cd"
  res$=""
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  ret_s{a$,b$}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckStrEq{res$,"abcd/cd/ab","result"}
  !CheckStrEq{a$,"ab","first"}
  !CheckStrEq{b$,"cd","second"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{function_return_noparams}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  r1=fn_np{}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{r1,42,"result"}
  !CheckEq{hits,11,"hits"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{function_return_params}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  r1=fn_p{6,7}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{r1,43,"result"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{function_return_string_params}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  x$=fn_s{"ab"}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckStrEq{x$,"ab!ab","result"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{function_return_string_noparams}
  hits=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  x$=fn_snp{}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckStrEq{x$,"result","result"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{a41,a40,"a4"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{unlk_own_rts}
  v=0:w=0
  PutReg a4,a40
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  own_rts{77}
  MOVE.l a7,d0 : PutReg d0,sp1
  PutReg a4,a41
  r1=v
  own_rts_two{5,6}
  MOVE.l a7,d0 : PutReg d0,sp2
  PutReg a4,a42
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{r1,77,"parameter"}
  !CheckEq{v,5,"first_of_two"}
  !CheckEq{w,6,"second_of_two"}
  !CheckEq{sp1-sp0,0,"stack_1"}
  !CheckEq{sp2-sp0,0,"stack_2"}
  !CheckEq{a41,a40,"a4_1"}
  !CheckEq{a42,a40,"a4_2"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{unlk_own_rts_in_gosub}      ; called with an entry of the list on top
  Goto uo_go
.uo_sub
  MOVE.l -4(a4),d0 : PutReg d0,hdin
  own_rts{21}
  Return
.uo_go
  v=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a7,d0 : PutReg d0,sp0
  Gosub uo_sub
  MOVE.l a7,d0 : PutReg d0,sp1
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  GetReg d0,sp0 : MOVE.l d0,a7
  !CheckEq{v,21,"parameter"}
  !CheckEq{sp1-sp0,0,"stack"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{asm_saves_a4_main}          ; Gosub, Return and a procedure after it
  Goto am_go
.am_sub
  hits+1
  Return
.am_go
  hits=0
  v=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  MOVE.l a4,-(a7)
  MOVE.l #$12345678,a4
  MOVE.l (a7)+,a4
  Gosub am_sub
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  asm_a4{4}
  MOVE.l -4(a4),d0 : PutReg d0,hd2
  !CheckEq{hits,1,"gosub"}
  !CheckEq{hd1,hd0,"list_after_gosub"}
  !CheckEq{v,13,"procedure"}
  !CheckEq{hd2,hd0,"list_after_procedure"}
!EndTestCase

!TestCase{asm_saves_a4_procedure}     ; a local and Gosub after the assembler
  v=0
  MOVE.l -4(a4),d0 : PutReg d0,hd0
  asm_a4{10}
  MOVE.l -4(a4),d0 : PutReg d0,hd1
  !CheckEq{v,31,"local_and_gosub"}
  !CheckEq{hd1,hd0,"list"}
!EndTestCase

!TestCase{leave_noparams}             ; UNLK a4 with an own RTS, and AsmExit
  seen=0
  PutReg a4,ra
  MOVE.l a7,d0 : PutReg d0,sp0
  own_rts_noparams{}
  MOVE.l a7,d0 : PutReg d0,sp1
  asmexit_noparams{}
  MOVE.l a7,d0 : PutReg d0,sp2
  PutReg a4,rb
  !CheckEq{seen,11,"called"}
  !CheckEq{sp1,sp0,"stack_own_rts"}
  !CheckEq{sp2,sp0,"stack_asmexit"}
  !CheckEq{rb,ra,"a4"}
!EndTestCase

!TestCase{a4_as_base_register}        ; the example of the website
  Goto bt_start
.bt_table
  Dc.w 10,20,30
.bt_start
  hits=0
  MOVE.l a4,-(a7)
  LEA bt_table(pc),a4
  MOVEQ #0,d0
  MOVE.w 2(a4),d0
  MOVE.l (a7)+,a4
  PutReg d0,v.l
  Gosub bt_hello
  !CheckEq{v,20,"value"}
  !CheckEq{hits,1,"gosub"}
  Goto bt_end
.bt_hello
  hits+1
  Return
.bt_end
!EndTestCase
