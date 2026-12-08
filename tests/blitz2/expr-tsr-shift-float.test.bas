; expr-tsr-shift-float (#1235, type-system-rework) - a shift with a whole
; or Quick left operand compiles under a Float destination (spec compiler/
; expression-types, "A shift keeps the type of its left operand", scenario
; "A shift under a Float destination"): the shift keeps the type of its
; left operand and converts to Float at the end (rf.f=b LSR 1 with b.b=3
; is 1.0, rf.f=q ASL 1 with q=1.25 is 2.5, the Quick shifted in 48.16; a
; constant with a point as the Quick variable of its value); a Float left
; operand stays refused (the data source
; expr-tsr-shift-float.test/float_left.bas).  The original refuses the
; operator under a Float destination ("Illegal Operator for Type"): its
; compile result is the declared deviation of its cells.
; Correct: the values of the spec's scenarios.
!TestCase{lsr_of_whole_under_float}
  b.b=3
  rf.f=b LSR 1
  !CheckFltNear{rf,1.0,0.000001,"rf_lsr"}
!EndTestCase

!TestCase{asl_of_quick_under_float}
  q=1.25
  rf.f=q ASL 1
  !CheckFltNear{rf,2.5,0.000001,"rf_asl"}
!EndTestCase

!TestCase{shifts_beside_float_term}
  b.b=3 : q=20000
  rf.f=(b LSL 2)+0.5
  !CheckFltNear{rf,12.5,0.000001,"rf_whole_sum"}
  rf=(q LSL 1)+0.5
  !CheckFltNear{rf,40000.5,0.01,"rf_quick_sum"}
!EndTestCase

; a constant with a point under a Float destination is the Quick variable
; of its value (the user's decision of 2026-12-08, "Wie Quick-Variable"):
; shifted, 1.5 LSL b 12.0 as hq LSL b (no warning: the shifted operand
; keeps its fraction bits); as a count, b LSR 1.5 1.0 and l ASR (3/2.0)
; 50000.0 (the count rounded down, the warning constfrac); a count that is
; not constant with a constant with a point in it, q LSR (1.5*q), is a
; Quick count rounded down at run time (2.25 to 2: .375; the user's answer
; "Ja, Quick, zur Laufzeit abgerundet"), as q LSR (qh*q)
!TestCase{point_constants_under_float}
  b.b=3 : l.l=100000 : hq=1.5 : qh=1.5 : q=1.5
  rf.f=1.5 LSL b
  !CheckFltNear{rf,12.0,0,"rf_shifted_const"}
  rf=hq LSL b
  !CheckFltNear{rf,12.0,0,"rf_shifted_var"}
  rf=b LSR 1.5
  !CheckFltNear{rf,1.0,0,"rf_count_const"}
  rf=b LSR qh
  !CheckFltNear{rf,1.0,0,"rf_count_var"}
  rf=l ASR (3/2.0)
  !CheckFltNear{rf,50000.0,0,"rf_count_fraction"}
  rf=q LSR (1.5*q)
  !CheckFltNear{rf,0.375,0,"rf_count_point_inside"}
  rf=q LSR (qh*q)
  !CheckFltNear{rf,0.375,0,"rf_count_var_inside"}
  rq.q=q LSR (1.5*q)
  !CheckQEq{rq,0.375,"rq_count_point_inside"}
!EndTestCase
