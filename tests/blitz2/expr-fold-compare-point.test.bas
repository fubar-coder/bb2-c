; expr-fold-compare-point (#1230) - a comparison of two equal constants
; with a fraction 16.16 cannot hold is true under a Quick destination.  The
; fold typed the left side under the type so far (a Quick: 0.1 cut to
; 0.0999908) and the right one under none (the Float 0.1), so
; x.q=(0.1=0.1) was 0 and x.q=(1.3<1.3) -1.
; Correct (spec compiler/expression-types, "A constant expression gives
; the value of its variable form" and "Comparisons compare the full
; value"): both sides are read alike (0.1 and 1.3 are Floats, not exact in
; 16.16 and not beside a Quick), so equal constants compare equal: -1 and
; 0, as their variable forms and the original.
!TestCase{under_a_quick}
  f1.f=0.1 : f2.f=0.1 : f3.f=1.3 : f4.f=1.3 : q1=1.25 : q2=1.25
  xq.q=(0.1=0.1)
  !CheckQEq{xq,-1,"x_equal_constants"}
  yq.q=(f1=f2)
  !CheckQEq{yq,-1,"y_equal_variables"}
  xq=(1.3<1.3)
  !CheckQEq{xq,0,"x_less_constants"}
  yq=(f3<f4)
  !CheckQEq{yq,0,"y_less_variables"}
  xq=(1.25=1.25)
  !CheckQEq{xq,-1,"x_exact_constants"}
  yq=(q1=q2)
  !CheckQEq{yq,-1,"y_exact_variables"}
!EndTestCase

!TestCase{other_destinations}
  f1.f=0.1 : f2.f=0.1
  xl.l=(0.1=0.1)
  !CheckEq{xl,-1,"x_long_constants"}
  yl.l=(f1=f2)
  !CheckEq{yl,-1,"y_long_variables"}
  xw.w=(0.1<>0.1)
  !CheckEq{xw,0,"x_word_constants"}
  yw.w=(f1<>f2)
  !CheckEq{yw,0,"y_word_variables"}
!EndTestCase
