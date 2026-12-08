; expr-tsr-const-bitshift (#1235, type-system-rework) - bit operators and
; shifts of constants (the user's decisions of 2026-11-29, Q-A and Q-B,
; and of 2026-12-08, "Wie Quick-Variable"; spec compiler/expression-types,
; "Bit operators take the whole part of a fraction", "A shift keeps the
; type of its left operand", "A shift count is a whole number"): a bit
; operator or shift of whole constants under a Float destination compiles
; like its form with a variable, its whole value converted to Float
; (rf.f=3 AND 3 is 3.0, rf.f=3 LSL 2 is 12.0); a constant shift count
; whose value is whole is a whole count also with a constant with a point
; in it (l ASR (3/1.5) shifts by 2); a shifted operation of whole class is
; shifted in its class's width ((3+-8) LSR b of a Long).  A constant with
; a point that is a Quick, or a constant expression with a fraction, as a
; count, a bit operand or a bit number of BitTst, BitSet, BitClr, BitChg
; is the Quick variable of its value, its whole part rounded down, also
; under a Float destination and folded (l ASR (3/2.0) shifts by 1, 1.5
; AND 3 is 1, 5 BitSet 1.5 sets bit 1), each beside its variable form; the
; fraction cut gives the warning constfrac (compiler-cli, warn_constfrac).
; What the classes refuse is refused (the data sources of
; expr-tsr-const-bitshift.test/: a constant with a point that is a Float
; by the classes at AND or Not, a shifted one, one as count).  The
; original refuses the constant forms under a Float destination
; ("Illegal Operator for Type"): its compile result is the declared
; deviation of its cells; it compiles the data sources but and_point.bas
; (w AND 30000.3, also refused there).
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

; the spec's scenario "A constant expression as count": l ASR (3/2.0) the
; count 1.5 rounded down to 1, as l ASR qd with a Quick 1.5; 3 LSL 2.5 and
; x LSL 2.0 as with the Quick variable
!TestCase{a_count_with_a_fraction}
  l.l=100000 : x.w=3 : qd=1.5 : qk=2.5
  r.l=l ASR (3/2.0)
  !CheckEq{r,50000,"r_const"}
  r=l ASR qd
  !CheckEq{r,50000,"r_var"}
  rq.q=3 LSL 2.5
  !CheckQEq{rq,12,"rq_const"}
  rq=3 LSL qk
  !CheckQEq{rq,12,"rq_var"}
  x=x LSL 2.0
  !CheckEq{x,12,"x_word"}
!EndTestCase

; constants with a point under a Float destination, folded, beside the
; forms with the Quick variable hq=1.5
!TestCase{point_constants_under_float}
  hq=1.5
  rf.f=1.5 AND 3
  !CheckFltNear{rf,1.0,0,"rf_and_const"}
  rf=hq AND 3
  !CheckFltNear{rf,1.0,0,"rf_and_var"}
  rf=1.5 LSL 2
  !CheckFltNear{rf,6.0,0,"rf_lsl_const"}
  rf=hq LSL 2
  !CheckFltNear{rf,6.0,0,"rf_lsl_var"}
  rf=Not 1.5
  !CheckFltNear{rf,-2.0,0,"rf_not_const"}
  rf=Not hq
  !CheckFltNear{rf,-2.0,0,"rf_not_var"}
!EndTestCase

; a bit number with a point (and a constant with a point as the left
; operand) of BitTst, BitSet, BitClr, BitChg: its whole part, folded and
; beside the forms with the Quick variables qh=1.5, qk=2.5 (BitTst, under a
; Word destination, folded only)
!TestCase{bit_numbers_with_a_point}
  a.w=5 : qh=1.5 : qk=2.5
  rl.l=5 BitSet 1.5
  !CheckEq{rl,7,"set_const"}
  rl=a BitSet 1.5
  !CheckEq{rl,7,"set_operand"}
  rl=a BitSet qh
  !CheckEq{rl,7,"set_var"}
  rl=1.5 BitSet 1
  !CheckEq{rl,3,"set_left_const"}
  rl=qh BitSet 1
  !CheckEq{rl,3,"set_left_var"}
  rw.w=5 BitTst 2.5
  !CheckEq{rw,-1,"tst_const"}
  rw=5 BitTst 1.5
  !CheckEq{rw,0,"tst_clear_const"}
  rl=5 BitClr 2.5
  !CheckEq{rl,1,"clr_const"}
  rl=a BitClr qk
  !CheckEq{rl,1,"clr_var"}
  rl=5 BitChg 1.5
  !CheckEq{rl,7,"chg_const"}
  rl=a BitChg qh
  !CheckEq{rl,7,"chg_var"}
  rf.f=a BitSet 1.5
  !CheckFltNear{rf,7.0,0,"set_float"}
!EndTestCase
