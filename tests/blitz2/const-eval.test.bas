; const-eval - the values of the constant evaluations (spec
; compiler/expression-types, "A constant evaluation keeps its values and
; errors"; OpenSpec change single-expression-emitter, task 4.1, its
; inventory reports/constants.md): a # constant, a NewType field's array
; size, the count of Dcb and the size of Ds, an operand of the inline
; assembler, a CNIF condition and a ~ constant are computed when the
; program is compiled, as a Long.  A constant evaluation may use only the
; libraries whose header allows it (lmullib, ldivlib, floatquicklib): it
; computes whole + - * /, the bit operators, the shifts, Not and the
; comparisons of whole numbers; a literal with a point is its whole value
; cut towards zero (1.9 is 1, Pi is 3), under a whole operation of the
; pass its value in that operation (1.5 LSL 2 is 6); a shift of a constant
; with a point is folded as its Quick variable form computes it and taken
; as a Long, rounded down (1.5 LSR 1 is .75, so 0); a constant with a
; point as a shift count is the Quick variable of its value (4 LSL 1.5
; shifts by 1, the warning constfrac).  The errors:
; const-eval-errors.  A product beyond 32 bits with the CD's libraries
; (lmullib's #199): libs/lmullib-cross-swap.  A literal beyond the
; num/den of the typing pass (an FFP value from 2^60 on, or below 2^-60;
; OpenSpec change single-expression-emitter, reports/fallbacks.md): the
; value of both is 0, as with the original compilers, whose code ran
; SPFix on it.
; Correct: the values of the checks, those of the previous compiler.
#w1=3*4-10/3
#w2=-7/2
#w3=1 LSL 10
#w4=$F0 AND $3C
#w5=3>2
#w6=Not 0
#w7=100000*3
#w8=1000000/7
#w9=3-Not 0
#w10=10 ASL 2
#w11=65536*65536
#w12=-100000/3
#w13=-32768*65536
#p1=1.9
#p2=Pi
#p3=10/4
#p4=1/3*300000
#p5=1.5 LSL 2
#p6=2.5 AND 1
#p7=Not 1.5
#p8=32767.9
#p9=1.5 AND 2.5
#p10=1.5 LSR 1
#p11=4 LSL 1.5
#m1=196608*30000
#m2=-196608*30000
#m3=196608*30000/1000
#b1=5000000000000000000.0
#b2=0.0000000000000000001
NEWTYPE .t
a.w[2*3+1]
b.l
End NEWTYPE

!TestCase{whole}
  !CheckEq{#w1,9,"w1"}
  !CheckEq{#w2,-3,"w2"}
  !CheckEq{#w3,1024,"w3"}
  !CheckEq{#w4,48,"w4"}
  !CheckEq{#w5,-1,"w5"}
  !CheckEq{#w6,-1,"w6"}
  !CheckEq{#w7,300000,"w7"}
  !CheckEq{#w8,142857,"w8"}
  !CheckEq{#w9,4,"w9"}
  !CheckEq{#w10,40,"w10"}
  !CheckEq{#w11,0,"w11"}
  !CheckEq{#w12,-33333,"w12"}
  !CheckEq{#w13,-2147483648,"w13"}
!EndTestCase

!TestCase{with_point}
  !CheckEq{#p1,1,"p1"}
  !CheckEq{#p2,3,"p2"}
  !CheckEq{#p3,2,"p3"}
  !CheckEq{#p4,0,"p4"}
  !CheckEq{#p5,6,"p5"}
  !CheckEq{#p6,0,"p6"}
  !CheckEq{#p7,-2,"p7"}
  !CheckEq{#p8,32767,"p8"}
  !CheckEq{#p9,0,"p9"}
  !CheckEq{#p10,0,"p10"}
  !CheckEq{#p11,8,"p11"}
!EndTestCase

!TestCase{lmullib}
  !CheckEq{#m1,1603272704,"m1"}
  !CheckEq{#m2,-1603272704,"m2"}
  !CheckEq{#m3,1603272,"m3"}
!EndTestCase

!TestCase{beyond_pass}
  !CheckEq{#b1,0,"b1"}
  !CheckEq{#b2,0,"b2"}
  MOVE.l #5000000000000000000.0,d0
  PutReg d0,a.l
  !CheckEq{a,0,"assembler"}
!EndTestCase

!TestCase{sizes}
  !CheckEq{SizeOf .t,18,"newtype"}
  !CheckEq{?d2-?d1,6,"dcb"}
  !CheckEq{Peek.b(?d1+5),7,"dcb_value"}
  !CheckEq{?d3-?d2,6,"ds"}
  Goto sizes_end
  .d1
  Dcb.b 2*3,3+4
  .d2
  Ds.b 3*2
  .d3
  .sizes_end
!EndTestCase

!TestCase{assembler}
  MOVEQ #2*3+1,d0
  PutReg d0,a.l
  MOVEQ #0,d0
  MOVE.w #as2-as1,d0
  PutReg d0,c.l
  !CheckEq{a,7,"moveq"}
  !CheckEq{c,4,"labels"}
  Goto as_end
  .as1
  Dcb.b 4,0
  .as2
  .as_end
!EndTestCase

!TestCase{cnif_and_tilde}
  r.l=0
  CNIF 2*3=6
  r=1
  CEND
  !CheckEq{r,1,"cnif"}
  z.l=~2*3~1
  !CheckEq{z,61,"tilde"}
!EndTestCase
