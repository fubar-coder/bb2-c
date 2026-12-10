; compiler-decimal-calc-beyond-long (#1321) - a calculation of whole
; decimal constants (+ - * / Mod, the minus sign) whose value is beyond the
; Long range is folded as a Long and wraps modulo 2^32 in every consumer:
; with q.q=1, If q<2147483647+1 is false (compared with -2147483648),
; r.l=(2147483647+1)/2 is -1073741824, If 65536*65536 is false, NPrint
; 100000*100000 prints 1410065408, CNIF 2147483647+1>0 is false.  blitz2
; 1.95 and 2.10 agree; under a Float destination and beside a Float they
; compute in Float (f.f=2147483647+1 is 2147483648), where the port
; before the fix took the wrapped Long (-2147483648) and beside a Quick it
; multiplied the wrapped Long (r.l=q*(2147483647+1) -536870912, the
; originals 0): the port's values are the deviations of compiler=port.
; A calculation beyond 2^47 (65536*65536*65536) compiles and wraps.
; Correct (spec compiler/expression-types, "A decimal constant calculation
; beyond the Long range keeps its exact value"): the exact value, a 48.16
; constant beside a Quick or a Float, under a Float destination, where no
; type is wanted, as a condition, in an ordering comparison also beside a
; Byte, Word or Long, in the comparison of a CNIF; / and Mod folded
; exactly; in =, <> and Case beside a Long a value outside the unsigned
; range of the width compared exactly (never equal); beyond 2^47-1, also a
; part of it, "Numeric Over Flow" (the data sources of
; compiler-decimal-calc-beyond-long.test/, asserted in the .toml).
; Agreement cases, the same in the originals and the port before and
; after the fix: where a whole value is needed the low 32 bits (a Long,
; Word or Byte destination, a # constant, Dc, an operand of the inline
; assembler, a ~ constant, an array index, a typed .l parameter, a Dim
; size, CNIF 65536*65536, a shift or bit operand, an operand beside a
; Long under a Long destination); =, <> and Case beside a Long with a
; value from 2147483648 to 4294967295 the Long of its bit pattern
; (D-057); under a Quick destination the wrap modulo 65536; a calculation
; with a $ or % number, or a # constant whose definition has one (also a
; mixed one), is a Long and wraps (the round rule on the notation, Q20).
; Each comparison is stored as r.l: -1 true, 0 false.
#k1=2147483647
#c1=2147483647+1
#c2=65536*65536
#kh=$7FFFFFFF+$1
#kp=%1111111111111111111111111111111+%1
#tag=$80080000
#x=$8000+12

Function.l tl{p.l}
  Function Return p
End Function

.dcv1
Dc.l 2147483647+1
.dcv2
Dc.l 100000*100000

; beside a Quick: the exact value
!TestCase{quick}
  q.q=1 : r.l=0
  r=(q<2147483648+0)
  !CheckEq{r,-1,"less_sum"}
  r=(q<2147483647+1)
  !CheckEq{r,-1,"less_sum1"}
  r=(q<65536*65536)
  !CheckEq{r,-1,"less_product"}
  r=(q<#k1+1)
  !CheckEq{r,-1,"less_hash_sum"}
  r=(q<-2147483648-1)
  !CheckEq{r,0,"less_negative"}
  q=0
  r=(q=65536*65536)
  !CheckEq{r,0,"equal_product"}
!EndTestCase

; a product beside a Quick: 0.25*2147483648
!TestCase{quick_product}
  q.q=0.25 : r.l=0
  r=q*(2147483647+1)
  !CheckEq{r,536870912,"product"}
!EndTestCase

; under a Float destination and beside a Float
!TestCase{float}
  f1.f=2147483647+1
  !CheckFltNear{f1,32768.0*65536.0,1000,"dest_sum"}
  f2.f=65536*65536
  !CheckFltNear{f2,65536.0*65536.0,1000,"dest_product"}
  f3.f=100000*100000
  !CheckFltNear{f3,100000.0*100000.0,10000,"dest_big_product"}
  f4.f=65536*65536/2
  !CheckFltNear{f4,32768.0*65536.0,1000,"dest_quotient"}
  g.f=1 : r.l=0
  r=(g<2147483647+1)
  !CheckEq{r,-1,"beside_less"}
  h.f=0.5
  g=h*(65536*65536)
  !CheckFltNear{g,32768.0*65536.0,1000,"beside_product"}
!EndTestCase

; where no type is wanted: Str$ a Float of the value; NPrint (the output
; asserted in the .toml)
!TestCase{no_type}
  s$=Str$(2147483647+1)
  !CheckStrEq{s$,"2.147483E+9","str_sum"}
  NPrint 100000*100000
  NPrint 196608*30000
!EndTestCase

; as a condition: If and While test the 48.16 value; a CNIF comparison
; compares the exact value
!TestCase{condition}
  r.l=0
  If 65536*65536 Then r=1
  !CheckEq{r,1,"if_product"}
  n.l=0
  While 65536*65536
    n=n+1
    If n=3 Then Goto cd_wend
  Wend
  .cd_wend
  !CheckEq{n,3,"while_product"}
  r=0
  CNIF 2147483647+1>0
  r=1
  CEND
  !CheckEq{r,1,"cnif_greater"}
!EndTestCase

; / and Mod folded exactly in 64 bits
!TestCase{quotient}
  r.l=(2147483647+1)/2
  !CheckEq{r,1073741824,"div_sum"}
  r=(2147483647+1) Mod 3
  !CheckEq{r,2,"mod_sum"}
  s.l=65536*65536/2
  !CheckEq{s,-2147483648,"div_product_low"}
!EndTestCase

; an ordering comparison beside a Byte, Word or Long: the exact value
!TestCase{whole_less}
  r.l=0
  l.l=1
  r=(l<2147483647+1)
  !CheckEq{r,-1,"long_less"}
  w.w=0
  r=(w>-2147483648-1)
  !CheckEq{r,-1,"word_greater"}
  a.b=0
  r=(a<65536*65536)
  !CheckEq{r,-1,"byte_less"}
!EndTestCase

; =, <> and Case with a value outside the unsigned range of the width:
; compared exactly, never equal.  rc: 1 the Case taken, 2 Default
!TestCase{equal_outside}
  r.l=0
  l.l=0
  r=(l=65536*65536)
  !CheckEq{r,0,"long_equal"}
  r=(l<>65536*65536)
  !CheckEq{r,-1,"long_not_equal"}
  w.w=0
  r=(w=2147483647+1)
  !CheckEq{r,0,"word_equal"}
  rc.l=0
  Select l
    Case 65536*65536 : rc=1
    Default : rc=2
  End Select
  !CheckEq{rc,2,"long_case"}
!EndTestCase

; a run of an even number of minus signs keeps the exact value, an odd
; one negates it (--(2147483647+1) is 2147483648)
#cm=--(2147483647+1)
!TestCase{minus_runs}
  s$=Str$(--(2147483647+1))
  !CheckStrEq{s$,"2.147483E+9","str_even"}
  q.q=1 : r.l=0
  r=(q<--(2147483647+1))
  !CheckEq{r,-1,"quick_less_even"}
  l.l=1
  r=(l<--(2147483647+1))
  !CheckEq{r,-1,"long_less_even"}
  r=(l<-(-(2147483647+1)))
  !CheckEq{r,-1,"long_less_nested"}
  f.f=---(65536*65536)
  !CheckFltNear{f,-65536.0*65536.0,1000,"float_odd"}
  g.f=--(65536*65536)
  !CheckFltNear{g,65536.0*65536.0,1000,"float_even"}
  !CheckEq{#cm,-2147483648,"hash_even"}
!EndTestCase

; agreement: =, <> and Case beside a Long with a value from 2147483648 to
; 4294967295 compare the Long of its bit pattern (D-057)
!TestCase{equal_pattern}
  r.l=0
  l.l=-2147483648
  r=(l=2147483647+1)
  !CheckEq{r,-1,"long_equal"}
  r=(l<>65536*32768)
  !CheckEq{r,0,"long_not_equal"}
  rc.l=0
  Select l
    Case 2147483647+1 : rc=1
    Default : rc=2
  End Select
  !CheckEq{rc,1,"long_case"}
!EndTestCase

; agreement: where a whole value is needed, the low 32 bits
!TestCase{whole_value}
  l.l=2147483647+1
  !CheckEq{l,-2147483648,"long_dest"}
  w.w=100000*100000
  !CheckEq{w,-7168,"word_dest"}
  b.b=65536*65536+3
  !CheckEq{b,3,"byte_dest"}
  !CheckEq{#c1,-2147483648,"hash_sum"}
  !CheckEq{#c2,0,"hash_product"}
  !CheckEq{Peek.l(?dcv1),-2147483648,"dc_sum"}
  !CheckEq{Peek.l(?dcv2),1410065408,"dc_product"}
  t.l=~2147483647+1~
  !CheckEq{t,-2147483648,"tilde"}
  !CheckEq{tl{2147483647+1},-2147483648,"param_long"}
  Dim ar.l(10)
  ar(65536*65536+3)=7
  !CheckEq{ar(3),7,"array_index"}
  Dim az.b(65536*65536+3)
  az(3)=5
  !CheckEq{az(3),5,"dim_size"}
  r.l=0
  CNIF 65536*65536
  r=1
  CEND
  !CheckEq{r,0,"cnif_product"}
  k.l=1
  r=k+(2147483647+1)
  !CheckEq{r,-2147483647,"beside_long"}
!EndTestCase

; agreement: the inline assembler takes the low 32 bits; 196608*30000 is
; the lmullib product modulo 2^32 (requirement "A library-dependent
; constant takes the port's rule")
!TestCase{assembler}
  MOVE.l #2147483647+1,d0
  PutReg d0,m1.l
  MOVE.l #100000*100000,d0
  PutReg d0,m2.l
  MOVE.l #196608*30000,d0
  PutReg d0,m3.l
  !CheckEq{m1,-2147483648,"sum"}
  !CheckEq{m2,1410065408,"product"}
  !CheckEq{m3,1603272704,"lmullib_product"}
!EndTestCase

; agreement: the operands of a shift and a bit operator, the low 32 bits
!TestCase{shift_bit}
  t.l=(2147483647+1) LSR 1
  !CheckEq{t,1073741824,"lsr"}
  u.l=(65536*65536+5) AND 7
  !CheckEq{u,5,"and"}
!EndTestCase

; agreement: under a Quick destination the whole number modulo 65536
!TestCase{quick_dest}
  q1.q=2147483647+1
  !CheckQEq{q1,0,"sum"}
  q2.q=100000*100000
  !CheckQEq{q2,-7168,"product"}
!EndTestCase

; agreement: a calculation of $ and % numbers wraps
!TestCase{pattern}
  q.q=1 : r.l=0
  r=(q<$7FFFFFFF+$1)
  !CheckEq{r,0,"quick_less"}
  l.l=$10000*$10000
  !CheckEq{l,0,"long_product"}
  !CheckEq{#kh,-2147483648,"hash_hex"}
  !CheckEq{#kp,-2147483648,"hash_binary"}
!EndTestCase

; agreement: a mixed calculation, and one with a # constant from a mixed
; definition, is a Long and wraps (the round rule on the notation, Q20)
!TestCase{mixed}
  q.q=1 : r.l=0
  r=(q<$7FFFFFFF+1)
  !CheckEq{r,0,"quick_less"}
  l.l=1
  r=(l<$7FFFFFFF+1)
  !CheckEq{r,0,"long_less"}
  r=#tag+11
  !CheckEq{r,-2146959349,"tag_sum"}
  !CheckEq{tl{$80080000+40},-2146959320,"param_tag"}
  w.w=$9000
  r=(w<($9000+12))
  !CheckEq{r,-1,"word_less_pattern"}
  w=32767
  r=(w<($9000+12))
  !CheckEq{r,-1,"word_less_max"}
  w=-30000
  r=(w<($9000-$10000))
  !CheckEq{r,-1,"word_less_negative"}
  w=$9000
  r=(w<($9000-$10000))
  !CheckEq{r,0,"word_not_less"}
  r=(q<#x*100000)
  !CheckEq{r,0,"quick_less_hash"}
  r=#x*100000
  !CheckEq{r,-1016967296,"hash_product"}
!EndTestCase
