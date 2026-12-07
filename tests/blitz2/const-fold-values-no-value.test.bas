; const-fold-values-no-value - a lone literal with a point whose FFP value
; has no exact value in the typing pass (OpenSpec change
; constant-fold-pass-values, task 3.1; the fallback of a fold is in
; const-fold-values-fallback), each beside its variable form.  Its FFP
; denominator is beyond 2^60 (-2.5E-12, the form of t40_print.bas:66) or its
; value from 2^60 on (9E+18): it is its FFP value with its minus sign, as Pi
; alone, under a Float as it is, under a Quick or a Long converted as the
; run-time conversion converts it (towards zero: 0); where that overflows
; (-9E+18 under a Long) the FFP value is converted when the program runs.
; Correct: the values of the checks, those of the variable forms.

!TestCase{lone_beyond}
  nf.f=-2.5E-12 : nq.q=-2.5E-12 : nl.l=-2.5E-12 : pf.f=2.5E-12
  a.f=2.5E-12
  vf.f=-a : vq.q=-a : vl.l=-a
  !CheckEq{Peek.l(&nf),$AFEBFF9A,"nf"}
  !CheckEq{Peek.l(&vf),$AFEBFF9A,"vf"}
  !CheckEq{Peek.l(&pf),$AFEBFF1A,"pf"}
  !CheckEq{nq,0,"nq"}
  !CheckEq{vq,0,"vq"}
  !CheckEq{nl,0,"nl"}
  !CheckEq{vl,0,"vl"}
!EndTestCase

!TestCase{lone_beyond_long}
  bl.l=-9E+18 : bf.f=-9E+18
  c.f=9E+18
  vbl.l=-c : vbf.f=-c
  !CheckEq{bl,vbl,"bl"}
  !CheckEq{Peek.l(&bf),Peek.l(&vbf),"bf"}
!EndTestCase
