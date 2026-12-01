; expr-float-bitop-compare (#1242) - a bit operator or shift with a whole
; left operand and a comparison as its right operand under a Float
; destination.  The build converts the comparison's boolean up to the type
; so far (#1182), under a Float destination to Float, and so refused
; rf.f=lv AND (l1=l1) with "Illegal Operator for Type"; the decision of a
; bit operator under a Float destination is the typing pass's (#1235), but
; the build did not hand it over when the right operand was a comparison.
; A port bug of the expression typing, not of the original.
; Correct: whole operands compile under a Float destination (spec
; compiler/expression-types, "Bit operators take whole operands"), the
; comparison's boolean takes the left operand's type ("A comparison as
; right operand keeps the left operand's type") and the whole result
; converts to Float at the end.  The issue's lines give the original's
; values (6 with lv=6, l1=3); a Long beyond the Word range keeps its value
; (65537; the original computes in Word and gives 1, #1182).  The lines
; that compiled before give their values as before; a whole constant as
; left operand gives the original's values too.  A Float left operand
; stays refused (tests/bug-orig/compiler/
; compiler-compare-right-operand-refused).
!TestBatchInit
  l1.l=3 : l2.l=2 : lv.l=6 : wv.w=6 : bv.b=6 : lb.l=65537
  rf.f=0 : rq.q=0 : rl.l=0
!EndTestBatchInit

!TestCase{issue_lines}
  rf=lv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"long_and_compare"}
  rf=wv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"word_and_compare"}
  rf=lv OR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_or_compare"}
  rf=lv AND l1=l1
  !CheckFltNear{rf,6.0,0.000001,"long_and_compare_unbracketed"}
!EndTestCase

!TestCase{more_operators}
  rf=bv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"byte_and_compare"}
  rf=wv OR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"word_or_compare"}
  rf=lv EOR (l1=l1)
  !CheckFltNear{rf,-7.0,0.000001,"long_eor_compare"}
  rf=lv EOR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_eor_false"}
  rf=lv AND (l1<>l1)
  !CheckFltNear{rf,0.0,0.000001,"long_and_false"}
  rf=lv OR (l1=l1)
  !CheckFltNear{rf,-1.0,0.000001,"long_or_true"}
  rf=lv LSL (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_lsl_compare"}
  rf=lv ASR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_asr_compare"}
!EndTestCase

!TestCase{left_type_kept}
  rf=lb AND (l1=l1)
  !CheckFltNear{rf,65537.0,0.000001,"long_beyond_word"}
  rf=(lv AND (l1=l1))+0.5
  !CheckFltNear{rf,6.5,0.000001,"in_a_float_sum"}
  rf=lv AND (l2<l1) AND 3
  !CheckFltNear{rf,2.0,0.000001,"chain"}
!EndTestCase

!TestCase{constant_left}
  rf=1 AND (l1=l1)
  !CheckFltNear{rf,1.0,0.000001,"one_and_true"}
  rf=7 AND (l1=l1)
  !CheckFltNear{rf,7.0,0.000001,"seven_and_true"}
  rf=1 AND (l1<>l1)
  !CheckFltNear{rf,0.0,0.000001,"one_and_false"}
  rf=6 OR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"six_or_false"}
  rf=1 AND l1=l1
  !CheckFltNear{rf,1.0,0.000001,"one_and_unbracketed"}
  rf=1 EOR (l1=l1)
  !CheckFltNear{rf,-2.0,0.000001,"one_eor_true"}
  rf=6 LSL (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"six_lsl_false"}
  rf=(l1=l1) AND 1
  !CheckFltNear{rf,1.0,0.000001,"true_and_one"}
!EndTestCase

!TestCase{unchanged_lines}
  rf=lv AND l2
  !CheckFltNear{rf,2.0,0.000001,"long_and_long"}
  rf=(l1=l1) AND lv
  !CheckFltNear{rf,6.0,0.000001,"compare_and_long"}
  rf=lv+(l1=l1)
  !CheckFltNear{rf,5.0,0.000001,"long_plus_compare"}
  rq=lv AND (l1=l1)
  !CheckQEq{rq,6,"quick_destination"}
  rl=lv AND (l1=l1)
  !CheckEq{rl,6,"long_destination"}
!EndTestCase
