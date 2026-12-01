; expr-float-bitop-compare-ab3 (#1242) - AB3 mode shares the expression
; typing of blitz2 (tests/blitz2/expr-float-bitop-compare.test.bas): a bit
; operator or shift with a whole left operand and a comparison as its right
; operand under a Float destination was refused ("Illegal Operator for
; Type"), as the comparison's boolean was converted up to Float.
; Correct: the issue's lines compile and give 6 (lv=6, l1=3), the other
; bit operators and a shift their whole values, converted to Float at the
; end.  A Long beyond the Word range is not checked here: AmiBlitz3
; converts the left operand down to Word (#1182, docs/ab3/variant.md),
; which a test of a port bug may not declare.
!TestBatchInit
  l1.l=3 : lv.l=6 : wv.w=6 : bv.b=6
  rf.f=0
!EndTestBatchInit

!TestCase{ab3_float_bitop_compare}
  rf=lv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"long_and_compare"}
  rf=wv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"word_and_compare"}
  rf=lv OR (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_or_compare"}
  rf=lv AND l1=l1
  !CheckFltNear{rf,6.0,0.000001,"long_and_compare_unbracketed"}
  rf=bv AND (l1=l1)
  !CheckFltNear{rf,6.0,0.000001,"byte_and_compare"}
  rf=lv EOR (l1=l1)
  !CheckFltNear{rf,-7.0,0.000001,"long_eor_compare"}
  rf=lv LSL (l1<>l1)
  !CheckFltNear{rf,6.0,0.000001,"long_lsl_compare"}
!EndTestCase
