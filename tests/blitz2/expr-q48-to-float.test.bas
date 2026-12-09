; expr-q48-to-float (#1289, OpenSpec change q48-to-float) - a 48.16 value
; converted to a Float: a Quick-class subtree below a Float operation, a
; minus sign of Quick class under a Float destination, a 48.16 Select with
; a Float Case, a Float Select with a 48.16 Case and the Float form of an
; untyped parameter.  The port's inline conversion computed SPFlt(high) *
; 65536 + SPFlt(low >> 1) * 2^-15 on the magnitude: bit 0 of the 16.16
; value was lost (1/65536 became 0.0) and the value rounded twice.
; Correct (spec compiler/expression-types, the conversion of a 48.16 value
; to a Float): the rule of floatquicklib's qutofl for every 48.16 value -
; the magnitude rounded half up to 24 bits, except that a fraction none of
; whose bits lies inside the mantissa is dropped - so a 48.16 value in the
; Quick range has the bits of a Quick variable of the same value; a
; constant expression of Quick class gives the bits of its variable form.
; The bits are those of exprarith_q48_ffp (the compiler's model).

; the issue's lines: a Quick-class subtree below a Float operation, and a
; minus sign of Quick class at the top under a Float destination
!TestCase{issue}
  q1.q=1.0 : b3.b=3 : f0.f=0 : qn.q=-2 : qa.q=0 : qb.q=1 : x.f=0
  Poke.l &qa,3
  x=q1/b3+q1/b3
  !CheckEq{Peek.l(&x),$AAAA0040,"sum_under_float"}
  x=q1/b3+f0
  !CheckEq{Peek.l(&x),$AAAA003F,"quotient_plus_float"}
  x=-(q1/b3)
  !CheckEq{Peek.l(&x),$AAAA00BF,"minus_quotient"}
  x=q1/b3+q1
  !CheckEq{Peek.l(&x),$AAAA8041,"quotient_plus_quick"}
  x=qn/b3+f0
  !CheckEq{Peek.l(&x),$AAAB00C0,"negative_quotient"}
  x=qa*qb+f0
  !CheckEq{Peek.l(&x),$C0000032,"three_units"}
!EndTestCase

; one unit of 1/65536 and its negation are not 0.0
!TestCase{one_unit}
  qa.q=0 : qm.q=0 : qb.q=1 : f0.f=0 : x.f=0
  Poke.l &qa,1 : Poke.l &qm,-1
  x=qa*qb+f0
  !CheckEq{Peek.l(&x),$80000031,"plus_one_unit"}
  x=qm*qb+f0
  !CheckEq{Peek.l(&x),$800000B1,"minus_one_unit"}
!EndTestCase

; the band where qutofl drops the fraction (256 + 1/65536): a 48.16 sum
; and a Quick variable of the same value give the same bits
!TestCase{band}
  q256.q=256 : qe.q=0 : f0.f=0 : x.f=0 : y.f=0 : t.q=0
  Poke.l &qe,1
  x=(q256+qe)+f0
  !CheckEq{Peek.l(&x),$80000049,"sum"}
  t=q256+qe
  y=t+f0
  !CheckEq{Peek.l(&y),$80000049,"quick_variable"}
  !CheckEq{Peek.l(&x),Peek.l(&y),"sum_as_the_quick"}
!EndTestCase

; beyond the Quick range: the same rule
!TestCase{wide}
  ql.q=30000.5 : wm.l=5 : lx.l=8388608 : lb.l=16777217 : qh.q=0.5 : q3h.q=0.75
  f0.f=0 : x.f=0
  x=ql*wm+f0
  !CheckEq{Peek.l(&x),$927CA052,"product"}
  x=(lx+qh)+f0
  !CheckEq{Peek.l(&x),$80000058,"half_dropped"}
  x=(lx+q3h)+f0
  !CheckEq{Peek.l(&x),$80000058,"three_quarters_dropped"}
  x=(lb+qh)+f0
  !CheckEq{Peek.l(&x),$80000159,"beyond_24_bits"}
  x=(-lb-qh)+f0
  !CheckEq{Peek.l(&x),$800001D9,"beyond_24_bits_negative"}
!EndTestCase

; a constant expression of Quick class gives the bits of its variable form
!TestCase{constant}
  q1.q=1.0 : b3.b=3 : q256.q=256 : qe.q=0 : f0.f=0 : x.f=0 : y.f=0
  Poke.l &qe,1
  x=1.0/3+f0
  y=q1/b3+f0
  !CheckEq{Peek.l(&x),$AAAA003F,"third"}
  !CheckEq{Peek.l(&x),Peek.l(&y),"third_as_variable"}
  x=(256+1.0/65536)+f0
  y=(q256+qe)+f0
  !CheckEq{Peek.l(&x),$80000049,"band"}
  !CheckEq{Peek.l(&x),Peek.l(&y),"band_as_variable"}
!EndTestCase

; the other places of the conversion: a 48.16 Select with a Float Case, a
; Float Select with a 48.16 Case, the Float form of an untyped parameter
; (a minus sign of Quick class under a Float destination: the issue's
; minus_quotient)
!TestCase{places}
  q1.q=1.0 : b3.b=3 : fc.f=0 : r.l=0 : q.q=1.5 : l.l=100000 : l1.l=1
  Poke.l &fc,$AAAA003F
  Select q1*l1/b3
    Case fc : r=1
    Default : r=9
  End Select
  !CheckEq{r,1,"wide_select_float_case"}
  Select fc
    Case q1*l1/b3 : r=2
    Default : r=9
  End Select
  !CheckEq{r,2,"float_select_wide_case"}
  a$=Str$(q+l)
  !CheckStrEq{a$,"100001.5","untyped_parameter"}
  a$=Str$(-q-l)
  !CheckStrEq{a$,"-100001.5","untyped_parameter_negative"}
!EndTestCase
