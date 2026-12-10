; compiler-asm-const-redefined (#1362) - a #constant redefined later in
; the source, used in an inline-assembler operand or a Dc element before the
; redefinition. Every operand and Dc element is evaluated at the end of the
; pass (asmconst keeps it, asmfixer evaluates it), where a constant has the
; last value it was given: #k=1 : MOVE.l #k+100000,d0 : #k=2 loads 100002.
; BASIC, If, a constant definition, CNIF, ~expr~ in BASIC and the counts of
; Dcb and Ds take the value at the line.
; Correct (decided 2026-12-10): a constant's value is the one at the line,
; also in assembler operands and Dc elements. A constant defined only after
; the line resolves at the end of the pass, like a forward label (case
; forward; it has the last value then).
DEFTYPE .l
Macro mk
MOVE.l #k+100000,d0
End Macro
#k=1

!TestCase{controls}
  zb = #k+100000
  If #k=1 Then zi=1 Else zi=2
  #c=#k+1
  CNIF #k=1
  zn=1
  CELSE
  zn=2
  CEND
  zt = ~#k~+100000
  Goto cskip
xcb1:
  Dcb.b #k,7
xcb2:
  Even
xds1:
  Ds.b #k
xds2:
  Even
cskip:
  !CheckEq{zb,100001,"basic"}
  !CheckEq{zi,1,"if"}
  !CheckEq{#c,2,"constdef"}
  !CheckEq{zn,1,"cnif"}
  !CheckEq{zt,100001,"cmake_basic"}
  !CheckEq{?xcb2-?xcb1,1,"dcb_count"}
  !CheckEq{?xds2-?xds1,1,"ds_count"}
!EndTestCase

!TestCase{at_line}
  Goto lskip
tabl:
  Dc.l #k+100000
tabw:
  Dc.w #k+1000
tabb:
  Dc.b #k
  Even
tabp:
  Dc.l k+100000
lskip:
  MOVE.l #k+100000,d0 : PutReg d0,za1
  MOVEQ #k,d0 : PutReg d0,za2
  MOVE.l ##k,d0 : PutReg d0,za3
  MOVE.l ##k+100000,d0 : PutReg d0,za4
  LEA k+100000,a0 : PutReg a0,za5
  !mk
  PutReg d0,za6
  MOVEQ #0,d0 : ADDQ.l #k,d0 : PutReg d0,za7
  MOVE.l #~#k~+100000,d0 : PutReg d0,za8
  #k=2
  !CheckEq{Peek.l(?tabl),100001,"dc_l"}
  !CheckEq{Peek.w(?tabw),1001,"dc_w"}
  !CheckEq{Peek.b(?tabb),1,"dc_b"}
  !CheckEq{Peek.l(?tabp),100001,"dc_l_name"}
  !CheckEq{za1,100001,"imm_long"}
  !CheckEq{za2,1,"moveq"}
  !CheckEq{za3,1,"imm_short"}
  !CheckEq{za4,100001,"imm_hash"}
  !CheckEq{za5,100001,"lea"}
  !CheckEq{za6,100001,"macro"}
  !CheckEq{za7,1,"addq"}
  !CheckEq{za8,100001,"cmake_operand"}
  MOVE.l #k+100000,d0 : PutReg d0,zc1
  #k=3
  !CheckEq{zc1,100002,"second_value"}
!EndTestCase

!TestCase{forward}
  MOVE.l #fw+100000,d0 : PutReg d0,zf1
  MOVE.l #fv+100000,d0 : PutReg d0,zf2
  Goto fskip
tabf:
  Dc.l #fw+100000
fskip:
  #fw=7
  #fv=7
  #fv=8
  !CheckEq{zf1,100007,"imm"}
  !CheckEq{Peek.l(?tabf),100007,"dc_l"}
  !CheckEq{zf2,100008,"redefined_later"}
!EndTestCase
