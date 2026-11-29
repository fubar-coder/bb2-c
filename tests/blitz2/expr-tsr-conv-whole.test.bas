; expr-tsr-conv-whole (#1235, type-system-rework) - the conversion to a
; whole destination rounds down and wraps (spec compiler/expression-types,
; "The conversion to a whole destination rounds down and wraps"): a Quick
; or 48.16 value converts to a Byte, Word or Long rounded down, a Float cut
; towards zero (as the original's SPFix); the result keeps the low 8, 16 or
; 32 bits; a Float beyond the Long range is cut towards zero and wraps to
; its low 32 bits, not saturated as SPFix does.  (Data.b with a point:
; expr-tsr-data.)  The cases beyond_the_range_* take the wrap to a Word, a
; Byte, a Long parameter and a Float constant as well (the f2l step: every
; conversion of a Float to a whole type goes through compilerlib's f2l).
; The original's values, where they differ, are the declared deviations.
; Correct: the values of the spec's scenarios; beyond the Long range the
; low 32 bits of the value cut towards zero (3e9: $B2D05E00).
Function.l fl{x.l}
  Function Return x
End Function

!TestCase{negative_fractions}
  f.f=-2.5 : q=-0.5 : v.f=-2.5 : n.w=3
  rl.l=-1.5
  !CheckEq{rl,-2,"r_exact_constant"}
  r1l.l=-1.4
  !CheckEq{r1l,-1,"r1_float_constant"}
  r2l.l=f
  !CheckEq{r2l,-2,"r2_float_variable"}
  w2.w=q
  !CheckEq{w2,-1,"w2_quick_variable"}
  r3l.l=v^n
  !CheckEq{r3l,-15,"r3_power"}
!EndTestCase

!TestCase{a_quotient_at_the_top}
  q=-3 : k.l=-10 : q2=1.5
  rl.l=q/2
  !CheckEq{rl,-2,"r_long"}
  xw.w=q/2
  !CheckEq{xw,-2,"x_word"}
  r2l.l=k/q2
  !CheckEq{r2l,-7,"r2_long_by_quick"}
!EndTestCase

!TestCase{beyond_the_range}
  l.l=100000 : f.f=1e10
  xw.w=l
  !CheckEq{xw,-31072,"x_word_wrap"}
  rl.l=f
  !CheckEq{rl,1410065408,"r_float_wrap"}
!EndTestCase

!TestCase{beyond_the_range_word_and_byte}
  g.f=3e9 : h.f=-3e9 : t.f=1073741824 : t=t*2
  rl.l=g
  !CheckEq{rl,-1294967296,"g_long_wrap"}
  r2l.l=h
  !CheckEq{r2l,1294967296,"h_long_wrap"}
  r3l.l=t
  !CheckEq{r3l,$80000000,"t_long_wrap"}
  xw.w=g
  !CheckEq{xw,24064,"g_word_low_word"}
  xb.b=g
  !CheckEq{xb,0,"g_byte_low_byte"}
!EndTestCase

!TestCase{beyond_the_range_parameter_and_constant}
  f.f=1e10
  rl.l=fl{f}
  !CheckEq{rl,1410065408,"long_parameter"}
  r2l.l=1e10
  !CheckEq{r2l,1410065408,"float_constant"}
!EndTestCase
