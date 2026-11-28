; expr-tsr-intrinsic (#1235, type-system-rework task 4.5) - Int and Frac
; of a 48.16 argument (spec compiler/expression-types, "Without a
; destination a 48.16 value is a Quick, a Long or a Float", and
; compiler/intrinsics): the argument has no wanted type, so Int and Frac
; take its full value, inline as for a Quick argument: Int its value
; towards zero as a Long (beyond the Long range wrapped, its low 32 bits),
; Frac the fraction with the argument's sign; Frac where it is not inline
; (here the argument of NPrint) is the library's call with the run-time
; form.  Without runtime error checking, with no library call more than
; the statement without Int or Frac (with the checking: intrinsic-int and
; intrinsic-frac); a whole part beyond the Long range with the checking:
; expr-tsr-intrinsic-checked.
; The original's values, where they differ, are the declared deviations.
; Correct: the full value's Int and Frac.
; jsrs{a,b}: the JSR instructions ($4EB9, every library call) of the code
; from label a to label b
Function.l jsrs{a.l,b.l}
  n.l=0
  While a<b
    If Peek.w(a)=$4EB9
      n=n+1 : a=a+4
    EndIf
    a=a+2
  Wend
  Function Return n
End Function

; Int of a sum beyond the Quick range, positive and negative
!TestCase{int_beyond_quick}
  q.q=1.5 : l.l=100000
.a3
  c.l=q+l
.a4
.a1
  c=Int(q+l)
.a2
  !CheckEq{c,100001,"positive"}
  !CheckEq{jsrs{?a1,?a2}-jsrs{?a3,?a4},0,"positive_extra_calls"}
  c=Int(-q-l)
  !CheckEq{c,-100001,"negative"}
  c=Int(q-l)
  !CheckEq{c,-99998,"negative_sum"}
!EndTestCase

; Int of a value in the Quick range (the 48.16 form too)
!TestCase{int_in_range}
  q.q=-1.75 : w.w=2
  c.l=Int(q*w)
  !CheckEq{c,-3,"product"}
  c=Int(q+w)
  !CheckEq{c,0,"sum"}
!EndTestCase

; Frac of a sum beyond the Quick range, as the whole right side of an
; assignment to a Quick (inline) and as the argument of NPrint (the call)
!TestCase{frac_beyond_quick}
  q.q=1.5 : l.l=100000
.b3
  r.q=q+l
.b4
.b1
  r=Frac(q+l)
.b2
  !CheckQEq{r,.5,"positive"}
  !CheckEq{jsrs{?b1,?b2}-jsrs{?b3,?b4},0,"positive_extra_calls"}
  r=Frac(-q-l)
  !CheckQEq{r,-.5,"negative"}
  NPrint Frac(q+l)
!EndTestCase

; without runtime error checking a whole part beyond the Long range wraps
; (its low 32 bits, as every conversion to a whole number)
!TestCase{int_wraps}
  q.q=1.5 : m.l=$40000000
  c.l=Int(q*m*4)
  !CheckEq{c,$80000000,"beyond_long"}
  c=Int(-q*m*4-0.5)
  !CheckEq{c,$80000000,"below_long"}
!EndTestCase
