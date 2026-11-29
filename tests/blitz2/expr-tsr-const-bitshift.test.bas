; expr-tsr-const-bitshift (#1235, type-system-rework) - bit operators and
; shifts of constants (the user's decisions of 2026-11-29, Q-A and Q-B; spec
; compiler/expression-types, "Bit operators take whole operands", "A shift
; keeps the type of its left operand", "A shift count is a whole number"):
; a bit operator or shift of whole constants under a Float destination
; compiles like its form with a variable, its whole value converted to
; Float (rf.f=3 AND 3 is 3.0, rf.f=3 LSL 2 is 12.0); a constant shift count
; whose value is whole is a whole count also with a constant with a point
; in it (l ASR (3/1.5) shifts by 2); a shifted operation of whole class is
; shifted in its class's width ((3+-8) LSR b of a Long).  What the classes
; refuse is refused (the data sources of expr-tsr-const-bitshift.test/: a
; constant with a point that is a Float by the classes at AND or Not, a
; shifted one, a constant with a point as count under a Quick destination,
; a constant count whose value is not whole).  The original refuses the
; constant forms under a Float destination and the counts with a point
; ("Illegal Operator for Type"): its compile result is the declared
; deviation of its cells; it compiles the data sources under a Byte or a
; Quick destination but and_point.bas (w AND 30000.3, also refused there).
; Correct: the values of the decisions.
!TestCase{and_of_constants_under_float}
  rf.f=3 AND 3
  !CheckFltNear{rf,3.0,0.000001,"rf_and"}
!EndTestCase

!TestCase{lsl_of_constants_under_float}
  rf.f=3 LSL 2
  !CheckFltNear{rf,12.0,0.000001,"rf_lsl"}
!EndTestCase

!TestCase{a_whole_count_with_a_point}
  l.l=100000
  r.l=l ASR (3/1.5)
  !CheckEq{r,25000,"r_asr"}
  r.l=l LSL -(40000=1.5)
  !CheckEq{r,100000,"r_lsl"}
!EndTestCase

!TestCase{a_long_constant_sum_shifted_right}
  b.b=1
  r.l=(3+-8) LSR b
  !CheckEq{r,2147483645,"r_lsr"}
!EndTestCase
