; expr-tsr-conv-quick (#1235, type-system-rework) - the conversion to a
; Quick (spec compiler/expression-types, "The conversion of a whole value
; to a Quick wraps" and "The conversion to a Quick saturates"): a whole
; value (a Byte, Word or Long, a whole expression, a folded whole
; constant, the result of a bit operator) wraps as the original does: the
; whole number modulo 65536 as the signed integer part, fraction 0; at
; every Quick destination (a variable, an array element, a field, a
; parameter, a function result). A 48.16 value converts rounded down to
; 1/65536, a Float cut towards zero to 1/65536 as in the original (the
; decision of 2026-11-30, "review 1's questions"; (-3)^3 is -27, SPPow's
; -27.0000057 cut), and both give $7FFFFFFF above the Quick range and
; $80000000 below it.
; The original wraps the 48.16 and Float values beyond the range, and its
; SPPow gives (-3)^3 a positive sign (#1189); its values are the declared
; deviations.
; Correct: the values of the spec's scenarios.
NewType .cvq
  x.q
End NewType
Function.q cvqret{x.l}
  Function Return x
End Function
Function.q cvqpar{x.q}
  Function Return x
End Function

!TestCase{a_whole_variable_wraps}
  b.b=3 : w.w=-3 : l.l=100000
  zq.q=l
  !CheckEq{Peek.l(&zq),$86A00000,"z_long"}
  l=$8000 : fl.q=l
  !CheckEq{Peek.l(&fl),$80000000,"l_8000"}
  l=32768 : fl=l
  !CheckEq{Peek.l(&fl),$80000000,"l_32768"}
  l=$FFFF : fl=l
  !CheckEq{Peek.l(&fl),$FFFF0000,"l_ffff"}
  l=$10000 : fl=l
  !CheckEq{Peek.l(&fl),0,"l_10000"}
  l=-32769 : fl=l
  !CheckEq{Peek.l(&fl),$7FFF0000,"l_below"}
  fl=w
  !CheckEq{Peek.l(&fl),$FFFD0000,"word"}
  fl=b
  !CheckEq{Peek.l(&fl),$30000,"byte"}
!EndTestCase

!TestCase{a_whole_expression_wraps}
  b.b=3 : w.w=-3 : l.l=100000 : sx.q=-5.5
  xq.q=b+100000
  !CheckEq{Peek.l(&xq),$86A30000,"x_whole_sum"}
  xq=l*2
  !CheckEq{Peek.l(&xq),$0D400000,"x_whole_product"}
  mx.q=w AND $fffc
  !CheckEq{Peek.l(&mx),$FFFC0000,"mx_and"}
  sx2.q=sx AND $fff0
  !CheckEq{Peek.l(&sx2),$FFF00000,"sx2_and"}
  xq=l OR 1
  !CheckEq{Peek.l(&xq),$86A10000,"x_or"}
!EndTestCase

!TestCase{a_whole_constant_wraps}
  fl.q=$8000
  !CheckEq{Peek.l(&fl),$80000000,"c_8000"}
  fl=32768
  !CheckEq{Peek.l(&fl),$80000000,"c_32768"}
  fl=$FFFF
  !CheckEq{Peek.l(&fl),$FFFF0000,"c_ffff"}
  fl=$10000
  !CheckEq{Peek.l(&fl),0,"c_10000"}
  fl=40000
  !CheckEq{Peek.l(&fl),$9C400000,"c_40000"}
  fl=-32769
  !CheckEq{Peek.l(&fl),$7FFF0000,"c_below"}
  fl=100000
  !CheckEq{Peek.l(&fl),$86A00000,"c_100000"}
  fl=$7FFF+1
  !CheckEq{Peek.l(&fl),$80000000,"c_folded_sum"}
  fl=$FF00 OR $FF
  !CheckEq{Peek.l(&fl),$FFFF0000,"c_folded_or"}
!EndTestCase

!TestCase{every_quick_destination_wraps}
  l.l=100000
  Dim cvqa.q(2)
  cvqa(1)=l
  !CheckEq{Peek.l(&cvqa(1)),$86A00000,"array"}
  DEFTYPE .cvq cvqv
  cvqv\x=l
  !CheckEq{Peek.l(&cvqv\x),$86A00000,"field"}
  rq.q=cvqret{l}
  !CheckEq{Peek.l(&rq),$86A00000,"result"}
  rq=cvqpar{l}
  !CheckEq{Peek.l(&rq),$86A00000,"parameter"}
!EndTestCase

!TestCase{saturation}
  q=1.5 : l.l=100000 : q2.q=1 : f.f=100000
  yq.q=q*40000
  !CheckEq{Peek.l(&yq),$7FFFFFFF,"y_product"}
  yq=l*q2
  !CheckEq{Peek.l(&yq),$7FFFFFFF,"y_long_times_quick"}
  yq=f
  !CheckEq{Peek.l(&yq),$7FFFFFFF,"y_float"}
!EndTestCase

!TestCase{a_float_cut_towards_zero}
  f.f=-144
  xq.q=f/10
  !CheckEq{Peek.l(&xq),$FFF1999A,"x_float_quotient"}
  f=-1.4
  xq=f
  !CheckEq{Peek.l(&xq),$FFFE999A,"x_negative_fraction"}
  f=1.4
  xq=f
  !CheckEq{Peek.l(&xq),$00016666,"x_positive_fraction"}
  v.f=-3 : n.q=3
  xq=v^n
  !CheckEq{Peek.l(&xq),$FFE50000,"x_power"}
  f=-100000
  xq=f
  !CheckEq{Peek.l(&xq),$80000000,"x_float_below"}
!EndTestCase
