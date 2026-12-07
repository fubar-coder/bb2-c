; const-fold-values-point-literals - a constant expression with a point is
; folded with its literals' binary values (#1292, an open bug of the
; original; OpenSpec change constant-fold-pass-values, task 1.1, slice 0).
; Each check names the value of the written decimal values, rounded once
; (design D2f: the value after the change); the port gives today the
; original's values (blitz2 1.95 with the CD's libraries), declared as the
; deviations of every cell.  The variable forms (companions of the cells, in
; the same cases) are the run-time code and give the same values in both.
; The change's fix (task 2.3) adds fixed-orig = 1292 to the configuration.
; Correct: the decimal values of the checks, rounded once.

!TestCase{quick_decimal}
  ; today (port and original) q1 $4CCB, q2 $E664, q3 $135C1, q5 $6FFFE,
  ; q6 $FFFFB335, q7 $E664 (every literal cut to 16.16 first); the variable
  ; forms vq* read the FFP values
  q1.q=0.1*3 : q2.q=0.3*3 : q3.q=1.1*1.1 : q5.q=0.7*10
  q6.q=-0.1*3 : q7.q=0.3+0.3+0.3
  !CheckEq{Peek.l(&q1),$00004CCC,"q1"}
  !CheckEq{Peek.l(&q2),$0000E666,"q2"}
  !CheckEq{Peek.l(&q3),$000135C2,"q3"}
  !CheckEq{Peek.l(&q5),$00070000,"q5"}
  !CheckEq{Peek.l(&q6),$FFFFB334,"q6"}
  !CheckEq{Peek.l(&q7),$0000E666,"q7"}
!EndTestCase

!TestCase{quick_decimal_variable}
  ; the variable forms of quick_decimal (vq4, the form of 100.3*2, is in
  ; const-fold-values-quick-decimal)
  a.f=0.1 : b.f=0.3 : c.f=1.1 : e.f=0.7
  vq1.q=a*3 : vq2.q=b*3 : vq3.q=c*c : vq5.q=e*10 : vq6.q=-a*3
  vq7.q=b+b+b
  !CheckEq{Peek.l(&vq1),$00004CCC,"vq1"}
  !CheckEq{Peek.l(&vq2),$0000E666,"vq2"}
  !CheckEq{Peek.l(&vq3),$000135C2,"vq3"}
  !CheckEq{Peek.l(&vq5),$00070000,"vq5"}
  !CheckEq{Peek.l(&vq6),$FFFFB334,"vq6"}
  !CheckEq{Peek.l(&vq7),$0000E666,"vq7"}
!EndTestCase

!TestCase{checkboard}
  ; CHECKBOARD.BB2:16-17; today cz1 $1B1562, cz2 $580581 (the variable
  ; form cv1 $1B13B1)
  cz1.q=352/(260*0.05) : cz2.q=352/(80*0.05)
  a.f=0.05 : cv1.q=352/(260*a)
  !CheckEq{Peek.l(&cz1),$001B13B1,"cz1"}
  !CheckEq{Peek.l(&cz2),$00580000,"cz2"}
  !CheckEq{Peek.l(&cv1),$001B13B1,"cv1"}
!EndTestCase

!TestCase{float_ten}
  ; today tf1 $C0000142 (as the variable form tv1)
  tf1.f=0.1*3*10
  a.f=0.1 : tv1.f=a*3*10
  !CheckEq{Peek.l(&tf1),$C0000042,"tf1"}
  !CheckEq{Peek.l(&tv1),$C0000142,"tv1"}
!EndTestCase

!TestCase{small_product}
  ; 0.001*0.001 (t02_float.bas:8): today of3 $8637BE2D, the FFP product of
  ; the two FFP values (as the variable form ov3); 10^-6's nearest Float is
  ; $8637BD2D
  of3.f=0.001*0.001
  oc.f=0.001 : ov3.f=oc*oc
  !CheckEq{Peek.l(&of3),$8637BD2D,"of3"}
  !CheckEq{Peek.l(&ov3),$8637BE2D,"ov3"}
!EndTestCase

!TestCase{float_quick_class}
  ; Quick-class subtrees under a Float, the constant forms: today kf1
  ; $AAAAAB40, kf2 $80000041, kf3 $C30C313C.  The variable forms are Quick
  ; (#1289, const-fold-values-quick-class)
  kf1.f=1.0/3+1.0/3 : kf2.f=1.0/3*3 : kf3.f=1.0/3.0/7.0
  !CheckEq{Peek.l(&kf1),$AAAA0040,"kf1"}
  !CheckEq{Peek.l(&kf2),$FFFF0040,"kf2"}
  !CheckEq{Peek.l(&kf3),$C30B6E3C,"kf3"}
!EndTestCase

!TestCase{pi_quick}
  ; (2*Pi)*(4/200) of LINE_TORUS1-6; today pa1 $202B (the variable form,
  ; const-fold-values-operand-types, case pi_quick_variable, is $2026)
  pa1.q=(2*Pi)*(4/200)
  !CheckEq{Peek.l(&pa1),$00002026,"pa1"}
!EndTestCase

!TestCase{lone_literal_fold}
  ; a lone literal keeps its reading (#1239, const-fold-values, case
  ; lone_literal); beside it the fold of the same literal: today lf2
  ; $A6666741, D2f the nearest Float of 1.3
  lf2.f=1.3+0
  !CheckEq{Peek.l(&lf2),$A6666641,"lf2"}
!EndTestCase

!TestCase{guard_quick}
  ; the constant forms (gqc*) read 1.3 cut to 16.16 ($14CCC) today; the
  ; variable forms are in const-fold-values-operand-types.  Today gqc1
  ; $FFFC199C, gqc2 $FFF30008, gqc3 $000CFFF8; gqc1 is -3.9 cut to 1/65536
  gqc1.q=-1.3*3 : gqc2.q=-1.3*10 : gqc3.q=1.3*10
  !CheckEq{Peek.l(&gqc1),$FFFC199A,"gqc1"}
  !CheckEq{Peek.l(&gqc2),$FFF30000,"gqc2"}
  !CheckEq{Peek.l(&gqc3),$000D0000,"gqc3"}
!EndTestCase
