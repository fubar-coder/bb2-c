; compiler-asm-cmake-operand (#1356) - an inline-assembler operand or a Dc
; element that starts with a constant maker ~expr~ is read after a bakup
; over its first character, so srcptr points into cmakebuff, which holds
; the constant's decimal text. asmconst keeps that pointer instead of the
; text (main source, no local label, more than 3 characters), and asmfixer
; evaluates it at the end of the pass, when cmakebuff holds the last ~expr~
; read anywhere before (here x = ~77~): the operand gets that one's value
; plus the text behind it, without any message.
; Correct (the manual's rule): ~5~+10+10 is 5+10+10. The controls (a #
; operand, Dc.w, Dc.l, a later Dc.w element, a short Dc.b) were never
; affected and come first, so that their own ~expr~ is the last one the
; original's asmfixer reads.
DEFTYPE .l

!TestCase{controls}
  r = 0
  MOVE.l #~5~+100000,d0
  PutReg d0,r
  !CheckEq{r,100005,"immediate"}
  r = 0
  MOVE.l #~5~+100001,d0
  ADD.l #~6~+100001,d0
  PutReg d0,r
  !CheckEq{r,200013,"immediate_two"}
  Goto c1
cw:
  Dc.w ~5~+1000+11
cl:
  Dc.l ~5~+100000
cb:
  Dc.b ~5~+1
  Even
cw2:
  Dc.w 1,~5~+1000+12
c1:
  !CheckEq{Peek.w(?cw),1016,"dc_w"}
  !CheckEq{Peek.l(?cl),100005,"dc_l"}
  !CheckEq{Peek.b(?cb),6,"dc_b_short"}
  !CheckEq{Peek.w(?cw2+2),1017,"dc_w_later"}
!EndTestCase

!TestCase{operand}
  Goto o1
d1:
  Dc.b ~5~+10+10
d2:
  Dc.b ~7~+10+10
  Even
d3:
  Dc ~5~+1000+10
d4:
  Dc.b 1,~5~+10+11
  Even
o1:
  r = 0
  LEA ~5~+100000,a0
  MOVE.l a0,d0
  PutReg d0,r
  x = ~77~
  !CheckEq{Peek.b(?d1),25,"dc_b_first"}
  !CheckEq{Peek.b(?d2),27,"dc_b_second"}
  !CheckEq{Peek.w(?d3),1015,"dc"}
  !CheckEq{Peek.b(?d4+1),26,"dc_b_later"}
  !CheckEq{r,100005,"lea"}
!EndTestCase
