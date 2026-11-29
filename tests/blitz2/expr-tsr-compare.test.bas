; expr-tsr-compare (#1235, type-system-rework) - comparisons compare the
; full value (spec compiler/expression-types, "Comparisons compare the
; full value"): a comparison, If, While, Until and Select/Case compare the
; exact values of both operands (whole, 48.16 or Float, the wider of the
; two) without converting them first; the result of a comparison is a
; Word, -1 or 0, converted at the destination.
; The original's values, where they differ, are the declared deviations.
; Correct: the values of the spec's scenarios.
!TestCase{a_quick_sum_beyond_the_range}
  q=20000.5
  rl.l=0
  If q+q>40000 Then rl=1
  !CheckEq{rl,1,"if_true"}
  r2l.l=(q+q>40000)
  !CheckEq{r2l,-1,"value_true"}
!EndTestCase

; the other statements that compare
!TestCase{while_until_select}
  q=20000.5
  rl.l=0
  While q+q>40000 AND rl<1
    rl+1
  Wend
  !CheckEq{rl,1,"while_true"}
  r2l.l=0
  Repeat
    r2l+1
  Until q+q>40000 OR r2l>1
  !CheckEq{r2l,1,"until_true"}
  q=20500.5
  r3l.l=0
  Select q+q
    Case 41001
      r3l=1
    Default
      r3l=2
  End Select
  !CheckEq{r3l,1,"select_case"}
!EndTestCase

!TestCase{a_whole_quotient_and_a_fraction}
  l.l=10
  rl.l=(l/3>3.2)
  !CheckEq{rl,0,"r_whole_quotient"}
  r2l.l=(l/3.0>3.2)
  !CheckEq{r2l,-1,"r2_point_quotient"}
!EndTestCase

; a condition without a comparison tests the full value too: q*l is 2^32,
; whose low 32 bits are 0
!TestCase{a_condition_with_a_wide_value}
  q=16384 : l.l=262144 : rl.l=0
  If q*l Then rl=1
  !CheckEq{rl,1,"if_true"}
  r2l.l=0
  While q*l
    r2l+1 : q=0
  Wend
  !CheckEq{r2l,1,"while_once"}
  q=16384 : r3l.l=0
  Repeat
    r3l+1 : If r3l>1 Then l=1
  Until q*l
  !CheckEq{r3l,1,"until_once"}
!EndTestCase

; a constant sum with a point that is a Float by its operands (0.1 beside
; the whole 3: spec "A constant with a point is read by its operands") is
; compared with a Quick in Float, on the full values (type-system-rework
; 3.1; rule P+ compared it exactly as a Quick: -1): q holds 3.1 cut down
; to 1/65536, which is not the Float 3.1
!TestCase{a_float_constant_beside_a_quick}
  q=3.1
  rw.w=(0.1+3=q)
  !CheckEq{rw,0,"float_sum_not_equal"}
  r2w.w=(3.1=q)
  !CheckEq{r2w,-1,"quick_literal_equal"}
!EndTestCase

; Not with a whole operand in a Float sum in a comparison: the whole
; result converted by the Float sum (type-system-rework 3.1; before: 0,
; the Not's whole value taken as a Float; the original -1)
!TestCase{a_not_in_a_float_comparison}
  f.f=2.5 : b.b=3
  rw.w=((Not b)+f<0)
  !CheckEq{rw,-1,"not_float_sum_below_zero"}
!EndTestCase
