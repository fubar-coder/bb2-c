; expr-tsr-mod (#1235, type-system-rework; #1197, #1198) - Mod takes the
; sign of the divisor (spec compiler/expression-types, "Mod takes the sign
; of the divisor"): Mod gives a-b*floor(a/b), the remainder has the
; divisor's sign, computed exactly with the fractions of its operands, also
; for two constants.  (A divisor 0: expr-tsr-div0-trap and
; expr-tsr-div0-checked.)
; The original's values (-7 Mod -3 is -4, #1197), where they differ, are
; the declared deviations.
; Correct: the values of the spec's scenarios.
!TestCase{signs}
  q=-7
  r1l.l=-7 Mod 3
  !CheckEq{r1l,2,"r1_negative_dividend"}
  r2l.l=7 Mod -3
  !CheckEq{r2l,-2,"r2_negative_divisor"}
  r3l.l=-7 Mod -3
  !CheckEq{r3l,-1,"r3_both_negative"}
  r4l.l=q Mod 2
  !CheckEq{r4l,1,"r4_quick_dividend"}
!EndTestCase

!TestCase{fractions}
  q=7.5 : p=0.5 : b.b=4
  xq.q=q Mod 2
  !CheckQEq{xq,1.5,"x_quick_whole"}
  yq.q=q Mod p
  !CheckQEq{yq,0,"y_quick_quick"}
  zq.q=b Mod 1.5
  !CheckQEq{zq,1,"z_byte_point"}
!EndTestCase

; a whole operand beyond the Word range (w+w, a Long): the Mod in 48.16
; (type-system-rework 3.1; rule P+ took it in 16.16: -5534.5)
!TestCase{long_operand}
  q=1.5 : w.w=30000
  xq.q=q Mod (w+w)
  !CheckQEq{xq,1.5,"x_word_sum"}
!EndTestCase

; a whole Mod with a Long under a Quick destination is the whole Mod,
; converted at the end (type-system-rework 3.1; rule P+ computed it as a
; Quick Mod of the Long taken as a Quick: 2), and a Mod with a Quick under
; a Float destination the exact Float Mod (D)
!TestCase{long_under_quick_and_float}
  l.l=100000 : b.b=3 : q=1.5
  xq.q=l Mod b
  !CheckQEq{xq,1,"x_long_mod_byte"}
  rf.f=l Mod q
  !CheckFltNear{rf,1.0,0.000001,"rf_long_mod_quick"}
  rg.f=q Mod l
  !CheckFltNear{rg,1.5,0.000001,"rg_quick_mod_long"}
!EndTestCase

!TestCase{two_constants}
  xq.q=5.25 Mod 2
  !CheckQEq{xq,1.25,"x_quick"}
  yw.w=5.25 Mod 2
  !CheckEq{yw,1,"y_word"}
  zq.q=-5.25 Mod 2
  !CheckQEq{zq,0.75,"z_negative_dividend"}
  rl.l=-5.25 Mod -2
  !CheckEq{rl,-2,"r_negative_both"}
!EndTestCase

; a Float Mod with a quotient beyond the Long range: the remainder found
; on the FFP values, not by a quotient that SPFix saturates (before: about
; 3.56e9); the variable and the constant form give the same value, also
; for a negative dividend (the floor Mod)
!TestCase{float_quotient_beyond_the_long_range}
  f.f=1e10 : g.f=3 : h.f=-1e10
  rf.f=f Mod g
  !CheckFltNear{rf,1.0,0.000001,"rf_variable"}
  rc.f=1e10 Mod 3
  !CheckFltNear{rc,1.0,0.000001,"rc_constant"}
  rn.f=h Mod g
  !CheckFltNear{rn,2.0,0.000001,"rn_negative_variable"}
  rm.f=-1e10 Mod 3
  !CheckFltNear{rm,2.0,0.000001,"rm_negative_constant"}
!EndTestCase
