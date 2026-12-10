; const-eval - the values of the constant evaluations (spec
; compiler/expression-types, "A constant evaluation keeps its values and
; errors"; OpenSpec change single-expression-emitter, task 4.1, its
; inventory reports/constants.md): a # constant, a NewType field's array
; size, the count of Dcb and the size of Ds, an operand of the inline
; assembler, a CNIF condition and a ~ constant are computed when the
; program is compiled, as a Long.  A constant evaluation may use only the
; libraries whose header allows it (lmullib, ldivlib, floatquicklib): it
; computes whole + - * /, the bit operators, the shifts, Not and the
; comparisons of whole numbers.  Only a whole value is taken (#1297, the
; user's decision of 2026-12-08, "Ablehnen wie das Original"): a literal
; with a point whose value is whole (2.0 is 2), and a constant with a point
; in a whole operation of the pass by the value the operation gives (1.5
; LSL 2 is 6, 1.5 LSL 1 3, 2.5 AND 1 0, Not 1.5 -2; a constant with a point
; as a shift count is the Quick variable of its value: 4 LSL 1.5 shifts by
; 1, the warning constfrac); a value that is not whole (1.9, Pi, 1.5 LSR 1)
; is "Illegal Constant Expression": const-eval-errors.  A minus sign
; before a constant with a point takes the whole negative value (#1296, the
; user's decision of 2026-12-09, "Ja, -2"): -2.0 is -2, -2147483648.0
; -2147483648, -1.5 LSL 1 -3; -1.5 stays refused (const-eval-errors).  A product beyond
; 32 bits with the CD's libraries (lmullib's #199):
; libs/lmullib-cross-swap.  A calculation of decimal numbers beyond the
; Long range is computed exactly and its value keeps the low 32 bits with
; the warning decwrap (#1321): 65536*65536 is 0, 196608*30000
; 1603272704, 196608*30000/1000 5898240 (before: 1603272, the quotient of
; the wrapped product).  A Float value beyond the Long range
; (5000000000000000000.0) is "Numeric Over Flow" (#1300):
; const-eval-overflow.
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
#p3=10/4
#p4=1/3*300000
#p5=1.5 LSL 2
#p6=2.5 AND 1
#p7=Not 1.5
#p9=1.5 AND 2.5
#p11=4 LSL 1.5
#p12=2.0
#p13=1.5 LSL 1
#n1=-2.0
#n2=-2147483648.0
#n3=-1.5 LSL 1
#n4=--2.0
#n5=-(2.0)
#n6=Not -2.0
#m1=196608*30000
#m2=-196608*30000
#m3=196608*30000/1000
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
  !CheckEq{#p3,2,"p3"}
  !CheckEq{#p4,0,"p4"}
  !CheckEq{#p5,6,"p5"}
  !CheckEq{#p6,0,"p6"}
  !CheckEq{#p7,-2,"p7"}
  !CheckEq{#p9,0,"p9"}
  !CheckEq{#p11,8,"p11"}
  !CheckEq{#p12,2,"p12"}
  !CheckEq{#p13,3,"p13"}
!EndTestCase

!TestCase{negated_point}
  !CheckEq{#n1,-2,"n1"}
  !CheckEq{#n2,-2147483648,"n2"}
  !CheckEq{#n3,-3,"n3"}
  !CheckEq{#n4,2,"n4"}
  !CheckEq{#n5,-2,"n5"}
  !CheckEq{#n6,1,"n6"}
  r.l=0
  CNIF -2.0
  r=1
  CEND
  CNIF Not -1.0
  r=2
  CEND
  !CheckEq{r,1,"cnif"}
  MOVEQ #-2.0,d0
  PutReg d0,a.l
  !CheckEq{a,-2,"moveq"}
!EndTestCase

!TestCase{lmullib}
  !CheckEq{#m1,1603272704,"m1"}
  !CheckEq{#m2,-1603272704,"m2"}
  !CheckEq{#m3,5898240,"m3"}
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
