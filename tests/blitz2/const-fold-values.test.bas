; const-fold-values - the values of the folded constants with a point, each
; beside its variable form (OpenSpec change constant-fold-pass-values, task
; 1.1, slice 0: the values of this commit, before any value changes).  The
; build's fold today reads a Float-class point literal by its FFP value and
; folds a Float operation by operation through mathffp (const-fold), a
; constant of Float class under a Quick by its digits cut to 16.16 (the
; "build value" of the block that the change removes).  Each cell names the
; value the change's D2f gives where it will differ ("D2f:") and, where it
; differs from the port's today, the original's ("orig": blitz2 1.95 with
; the CD's libraries, measured by a scratch run of this source; the test has
; no cell of the original, because a declared deviation without a fix would
; make it an open bug).  The variable form of a cell is the same operation
; on variables: the run-time code, mathffp's routines, one operation after
; the other.
; The guard of the user's answer of 2026-12-07 (turning `-1.3*l` under a
; Long into `-1*l` is not acceptable): a constant with a point is never whole
; (spec compiler/expression-types, "A constant with a point is read by its
; operands"); the cases guard_long and guard_word keep their values in every
; task of the change.  l = 10 tells the readings apart: -1.3*l is -13, not
; -10 (l = 3 and -3 cut -3.9 and 3.9 to -3 and 3 in both readings).  The
; constant forms under a Quick destination (guard_quick, gqc*) read each
; literal cut to 16.16 today (-1.3*10 is -12.99987); D2f gives their exact
; values (named per cell), which are not whole either.
; Correct: the values of the checks, those of the previous compiler.

!TestCase{quick_decimal}
  ; D2f: q1 $4CCC (variable $4CCC, original $4CCB), q2 $E666 (orig $E664),
  ; q3 $135C2 (orig $135C1), q4 $C89999 (variable and orig $C8999A), q5 $70000
  ; (orig $6FFFE), q6 $FFFFB334 (orig $FFFFB335), q7 $E666 (orig $E664);
  ; today only q4 differs from the original ($C8999A)
  q1.q=0.1*3 : q2.q=0.3*3 : q3.q=1.1*1.1 : q4.q=100.3*2 : q5.q=0.7*10
  q6.q=-0.1*3 : q7.q=0.3+0.3+0.3
  !CheckEq{Peek.l(&q1),$00004CCB,"q1"}
  !CheckEq{Peek.l(&q2),$0000E664,"q2"}
  !CheckEq{Peek.l(&q3),$000135C1,"q3"}
  !CheckEq{Peek.l(&q4),$00C89998,"q4"}
  !CheckEq{Peek.l(&q5),$0006FFFE,"q5"}
  !CheckEq{Peek.l(&q6),$FFFFB335,"q6"}
  !CheckEq{Peek.l(&q7),$0000E664,"q7"}
!EndTestCase

!TestCase{quick_decimal_variable}
  ; the variable forms of quick_decimal
  a.f=0.1 : b.f=0.3 : c.f=1.1 : d.f=100.3 : e.f=0.7
  vq1.q=a*3 : vq2.q=b*3 : vq3.q=c*c : vq4.q=d*2 : vq5.q=e*10 : vq6.q=-a*3
  vq7.q=b+b+b
  !CheckEq{Peek.l(&vq1),$00004CCC,"vq1"}
  !CheckEq{Peek.l(&vq2),$0000E666,"vq2"}
  !CheckEq{Peek.l(&vq3),$000135C2,"vq3"}
  !CheckEq{Peek.l(&vq4),$00C8999A,"vq4"}
  !CheckEq{Peek.l(&vq5),$00070000,"vq5"}
  !CheckEq{Peek.l(&vq6),$FFFFB334,"vq6"}
  !CheckEq{Peek.l(&vq7),$0000E666,"vq7"}
!EndTestCase

!TestCase{quick_unchanged}
  ; D2f keeps these (the block's value is the decimal value cut, #1250's
  ; digits for the lone literal): the variable form reads the FFP value;
  ; orig (the FFP value cut): q1 $75304D00, q2 $80010000, q3 $80199A,
  ; q4 $682A6680, q5 $75316640
  q1.q=30000.3+0 : q2.q=1-32767.9999 : q3.q=128.1+0 : q4.q=13333.2*2
  q5.q=20000.7+10000.7
  !CheckEq{Peek.l(&q1),$75304CCC,"q1"}
  !CheckEq{Peek.l(&q2),$80010007,"q2"}
  !CheckEq{Peek.l(&q3),$00801999,"q3"}
  !CheckEq{Peek.l(&q4),$682A6666,"q4"}
  !CheckEq{Peek.l(&q5),$75316666,"q5"}
!EndTestCase

!TestCase{quick_unchanged_variable}
  a.f=30000.3 : b.f=32767.9999 : c.f=128.1 : d.f=13333.2 : e.f=20000.7
  g.f=10000.7
  vu1.q=a+0 : vu2.q=1-b : vu3.q=c+0 : vu4.q=d*2 : vu5.q=e+g
  !CheckEq{Peek.l(&vu1),$75304D00,"vu1"}
  !CheckEq{Peek.l(&vu2),$80010000,"vu2"}
  !CheckEq{Peek.l(&vu3),$0080199A,"vu3"}
  !CheckEq{Peek.l(&vu4),$682A6680,"vu4"}
  !CheckEq{Peek.l(&vu5),$75316680,"vu5"}
!EndTestCase

!TestCase{checkboard}
  ; CHECKBOARD.BB2:16-17; D2f: cz1 $1B13B1 (orig $1B1562), cz2 $580000 (orig
  ; $580581)
  cz1.q=352/(260*0.05) : cz2.q=352/(80*0.05)
  a.f=0.05 : cv1.q=352/(260*a)
  !CheckEq{Peek.l(&cz1),$001B1562,"cz1"}
  !CheckEq{Peek.l(&cz2),$00580581,"cz2"}
  !CheckEq{Peek.l(&cv1),$001B13B1,"cv1"}
!EndTestCase

!TestCase{float_ten}
  ; D2f: tf1 $C0000042 (the variable form and the original $C0000142)
  tf1.f=0.1*3*10
  a.f=0.1 : tv1.f=a*3*10
  !CheckEq{Peek.l(&tf1),$C0000142,"tf1"}
  !CheckEq{Peek.l(&tv1),$C0000142,"tv1"}
!EndTestCase

!TestCase{float_quick_class}
  ; Quick-class subtrees under a Float: D2f kf1 $AAAA0040 (orig $AAAAAB40,
  ; variable $AAA80040), kf2 $FFFF0040 (orig $80000041, variable $FFFC0040),
  ; kf3 $C30B6E3C (orig $C30C313C, variable $C309253C); the variable forms
  ; are Quick (#1289); the original's variable forms are its folded values
  kf1.f=1.0/3+1.0/3 : kf2.f=1.0/3*3 : kf3.f=1.0/3.0/7.0
  ka.q=1.0 : kb.q=3.0 : kc.q=7.0
  kv1.f=ka/kb+ka/kb : kv2.f=ka/kb*3 : kv3.f=ka/kb/kc
  !CheckEq{Peek.l(&kf1),$AAAAAB40,"kf1"}
  !CheckEq{Peek.l(&kf2),$80000041,"kf2"}
  !CheckEq{Peek.l(&kf3),$C30C313C,"kf3"}
  !CheckEq{Peek.l(&kv1),$AAA80040,"kv1"}
  !CheckEq{Peek.l(&kv2),$FFFC0040,"kv2"}
  !CheckEq{Peek.l(&kv3),$C309253C,"kv3"}
!EndTestCase

!TestCase{pi_folds}
  ; (2*Pi)*(4/200) of LINE_TORUS1-6; D2f: pa1 $2026 (orig $202B, variable
  ; $2026; orig pv1 $202B); Pi in a fold
  pa1.q=(2*Pi)*(4/200)
  p.f=Pi : pv1.q=(2*p)*(4/200)
  pf1.f=Pi*2 : pf2.f=Pi/2+1 : pv2.f=p*2 : pv3.f=p/2+1
  !CheckEq{Peek.l(&pa1),$0000202B,"pa1"}
  !CheckEq{Peek.l(&pv1),$00002026,"pv1"}
  !CheckEq{Peek.l(&pf1),$C90FDA43,"pf1"}
  !CheckEq{Peek.l(&pv2),$C90FDA43,"pv2"}
  !CheckEq{Peek.l(&pf2),$A487ED42,"pf2"}
  !CheckEq{Peek.l(&pv3),$A487ED42,"pv3"}
!EndTestCase

!TestCase{overflow_forms}
  ; the forms whose exact decimal value leaves 64 bits (D2.2: the fallback,
  ; the variable form bit for bit; of1 underflows to 0 in FFP)
  of1.f=1E-6*1E-6*1E-6*1E-6 : of2.f=0.1*0.1*0.1 : of3.f=0.001*0.001
  oa.f=1E-6 : ob.f=0.1 : oc.f=0.001
  ov1.f=oa*oa*oa*oa : ov2.f=ob*ob*ob : ov3.f=oc*oc
  !CheckEq{Peek.l(&of1),0,"of1"}
  !CheckEq{Peek.l(&of2),$83126F37,"of2"}
  !CheckEq{Peek.l(&of3),$8637BE2D,"of3"}
  !CheckEq{Peek.l(&ov1),0,"ov1"}
  !CheckEq{Peek.l(&ov2),$83126F37,"ov2"}
  !CheckEq{Peek.l(&ov3),$8637BE2D,"ov3"}
!EndTestCase

!TestCase{literal_forms}
  ; an exponent or no whole part inside a fold (a literal whose digits the
  ; reader does not keep: the fallback)
  xf1.f=1E-6*3 : xf2.f=1.5E3*0.1 : xf3.f=.25*0.1
  xa.f=1E-6 : xb.f=1.5E3 : xc.f=0.1 : xd.f=.25
  xv1.f=xa*3 : xv2.f=xb*xc : xv3.f=xd*xc
  !CheckEq{Peek.l(&xf1),$C9539C2E,"xf1"}
  !CheckEq{Peek.l(&xf2),$96000048,"xf2"}
  !CheckEq{Peek.l(&xf3),$CCCCCD3B,"xf3"}
  !CheckEq{Peek.l(&xv1),$C9539C2E,"xv1"}
  !CheckEq{Peek.l(&xv2),$96000048,"xv2"}
  !CheckEq{Peek.l(&xv3),$CCCCCD3B,"xv3"}
!EndTestCase

!TestCase{lone_literal}
  ; a lone literal keeps its reading (#1239); beside the fold of the same
  ; literal.  D2f: lf2 $A6666641 (the nearest Float of 1.3); lf1 stays
  lf1.f=1.3 : lf2.f=1.3+0
  !CheckEq{Peek.l(&lf1),$A6666741,"lf1"}
  !CheckEq{Peek.l(&lf2),$A6666741,"lf2"}
!EndTestCase

!TestCase{comparison}
  ; D2f: mb1 is -1 (the exact values 0.1*3 and 0.3 are equal), as orig's
  ; (its FFP product equals the FFP 0.3); the variable form
  ; compares two FFP values (here equal: -1)
  If 0.1*3=0.3 Then mb1.l=-1 Else mb1.l=0
  ma.f=0.1 : If ma*3=0.3 Then mv1.l=-1 Else mv1.l=0
  !CheckEq{mb1,0,"mb1"}
  !CheckEq{mv1,-1,"mv1"}
!EndTestCase

!TestCase{divisor_exact_zero}
  ; D5: the exact divisor is 0 (0.1*3*10-3), the FFP divisor is not
  ; ($40000042 - 3): the source compiles and the quotient is today's (about
  ; 4194304); the same under a second fold
  x.f=1/(0.1*3*10-3)
  !CheckEq{Peek.l(&x),$80000057,"x"}
!EndTestCase

!TestCase{guard_long}
  ; the guard: a constant with a point is never whole; whole destinations
  ; never move
  l1.l=3 : l2.l=-3 : l3.l=10
  glg1.l=-1.3*l1 : glg2.l=-1.3*l2 : glg3.l=-1.3*l3
  glg4.l=1.3*l1 : glg5.l=1.3*l2 : glg6.l=1.3*l3
  glc1.l=-1.3*3 : glc2.l=-1.3*10 : glc3.l=1.3*10
  !CheckEq{glg1,-3,"glg1"}
  !CheckEq{glg2,3,"glg2"}
  !CheckEq{glg3,-13,"glg3"}
  !CheckEq{glg4,3,"glg4"}
  !CheckEq{glg5,-3,"glg5"}
  !CheckEq{glg6,13,"glg6"}
  !CheckEq{glc1,-3,"glc1"}
  !CheckEq{glc2,-13,"glc2"}
  !CheckEq{glc3,13,"glc3"}
!EndTestCase

!TestCase{guard_word}
  l1.l=3 : l2.l=-3 : l3.l=10
  gwg1.w=-1.3*l1 : gwg2.w=-1.3*l2 : gwg3.w=-1.3*l3
  gwg4.w=1.3*l1 : gwg5.w=1.3*l2 : gwg6.w=1.3*l3
  gwc1.w=-1.3*3 : gwc2.w=-1.3*10 : gwc3.w=1.3*10
  !CheckEq{gwg1,-3,"gwg1"}
  !CheckEq{gwg2,3,"gwg2"}
  !CheckEq{gwg3,-13,"gwg3"}
  !CheckEq{gwg4,3,"gwg4"}
  !CheckEq{gwg5,-3,"gwg5"}
  !CheckEq{gwg6,13,"gwg6"}
  !CheckEq{gwc1,-3,"gwc1"}
  !CheckEq{gwc2,-13,"gwc2"}
  !CheckEq{gwc3,13,"gwc3"}
!EndTestCase

!TestCase{guard_quick}
  ; the variable forms (gqg*) multiply the Float 1.3 by a Long; the constant
  ; forms (gqc*) read 1.3 cut to 16.16 ($14CCC) today.  D2f: gqc1 $FFFC199A
  ; (-3.9 cut to 1/65536), gqc2 $FFF30000 (-13), gqc3 $000D0000 (13).  The
  ; original's variable forms are its constant forms (1.3 cut to 16.16:
  ; gqg1 $FFFC199C, gqg2 $3E664, gqg3 $FFF30008, gqg4 $3E664, gqg5 $FFFC199C,
  ; gqg6 $CFFF8)
  l1.l=3 : l2.l=-3 : l3.l=10
  gqg1.q=-1.3*l1 : gqg2.q=-1.3*l2 : gqg3.q=-1.3*l3
  gqg4.q=1.3*l1 : gqg5.q=1.3*l2 : gqg6.q=1.3*l3
  gqc1.q=-1.3*3 : gqc2.q=-1.3*10 : gqc3.q=1.3*10
  !CheckEq{Peek.l(&gqg1),$FFFC199A,"gqg1"}
  !CheckEq{Peek.l(&gqg2),$0003E666,"gqg2"}
  !CheckEq{Peek.l(&gqg3),$FFF30000,"gqg3"}
  !CheckEq{Peek.l(&gqg4),$0003E666,"gqg4"}
  !CheckEq{Peek.l(&gqg5),$FFFC199A,"gqg5"}
  !CheckEq{Peek.l(&gqg6),$000D0000,"gqg6"}
  !CheckEq{Peek.l(&gqc1),$FFFC199C,"gqc1"}
  !CheckEq{Peek.l(&gqc2),$FFF30008,"gqc2"}
  !CheckEq{Peek.l(&gqc3),$000CFFF8,"gqc3"}
!EndTestCase
