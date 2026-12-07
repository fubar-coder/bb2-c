; const-fold-values - the values of the folded constants with a point that the
; port and the original give alike and that the change's fold does not move
; (OpenSpec change constant-fold-pass-values, task 1.1, slice 0: the values
; of this commit, before any value changes).  The original (blitz2 1.95 with
; the CD's libraries) runs every case: no cell deviates.  The cells that
; deviate are split by their cause into the tests const-fold-values-*:
; -operand-types (the variable forms the port types by their operands,
; #1235), -quick-decimal (the decimal reading of Quick constants, #1250),
; -point-literals (the fold values the change corrects, #1292), -compare
; (If 0.1*3=0.3, #1293), -quick-class (#1289).
; The guard of the user's answer of 2026-12-07 (turning `-1.3*l` under a
; Long into `-1*l` is not acceptable): a constant with a point is never whole
; (spec compiler/expression-types, "A constant with a point is read by its
; operands"); the cases guard_long and guard_word keep their values in every
; task of the change.  l = 10 tells the readings apart: -1.3*l is -13, not
; -10 (l = 3 and -3 cut -3.9 and 3.9 to -3 and 3 in both readings).
; Correct: the values of the checks, those of the previous compiler.

!TestCase{pi_folds}
  ; Pi in a fold, the Float forms (the Quick forms of the (2*Pi)*(4/200) of
  ; LINE_TORUS1-6 are in const-fold-values-point-literals, case pi_quick, and
  ; const-fold-values-operand-types, case pi_quick_variable)
  p.f=Pi
  pf1.f=Pi*2 : pf2.f=Pi/2+1 : pv2.f=p*2 : pv3.f=p/2+1
  !CheckEq{Peek.l(&pf1),$C90FDA43,"pf1"}
  !CheckEq{Peek.l(&pv2),$C90FDA43,"pv2"}
  !CheckEq{Peek.l(&pf2),$A487ED42,"pf2"}
  !CheckEq{Peek.l(&pv3),$A487ED42,"pv3"}
!EndTestCase

!TestCase{overflow_forms}
  ; of1's exact decimal value leaves 64 bits (D2.2: the fallback, the
  ; variable form bit for bit; it underflows to 0 in FFP); of2's is 1/1000,
  ; whose nearest Float the FFP product gives too (0.001*0.001, which moves,
  ; is in const-fold-values-point-literals, case small_product)
  of1.f=1E-6*1E-6*1E-6*1E-6 : of2.f=0.1*0.1*0.1
  oa.f=1E-6 : ob.f=0.1
  ov1.f=oa*oa*oa*oa : ov2.f=ob*ob*ob
  !CheckEq{Peek.l(&of1),0,"of1"}
  !CheckEq{Peek.l(&of2),$83126F37,"of2"}
  !CheckEq{Peek.l(&ov1),0,"ov1"}
  !CheckEq{Peek.l(&ov2),$83126F37,"ov2"}
!EndTestCase

!TestCase{literal_forms}
  ; an exponent or no whole part inside a fold: the reader keeps their
  ; digits and decimal exponent, so they fold by their decimal values
  ; (3E-6, 150, 0.025), whose nearest Floats the FFP products give too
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
  ; literal, in const-fold-values-point-literals (case lone_literal_fold)
  lf1.f=1.3
  !CheckEq{Peek.l(&lf1),$A6666741,"lf1"}
!EndTestCase

!TestCase{divisor_exact_zero}
  ; D5: the exact divisor is 0 (0.1*3*10-3), the FFP divisor is not: the
  ; source compiles, the fold has no exact value and is computed in FFP as
  ; its variable form (the fallback, D2.2), the original's quotient (about
  ; 4194304); task 4.1 makes it "Division by Zero"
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
