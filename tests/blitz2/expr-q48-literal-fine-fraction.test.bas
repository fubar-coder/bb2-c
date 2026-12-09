; expr-q48-literal-fine-fraction (#1316) - a literal with a point from 2^31
; to 2^47 beside a Quick is a 48.16 constant of its written value, also with
; a fraction finer than 1/2 (spec compiler/expression-types, "A constant
; with a point beyond the Quick range beside a Quick is a 48.16 constant").
; The port computed its 48.16 value as n*65536/d, n/d the Quick-class value;
; from 2^47 on the product n*65536 overflowed (2147483648.00002 is
; (2^47+1)/65536), and the literal kept the build's Float leaf code where a
; 48.16 value was expected: NPrint q+2147483648.00002 printed -32766.9985,
; l.l=q+2147483648.00002 gave -32767, r.q=q+2147483648.00002 gave 0.
; Correct: the values of the same literal with the fraction .5, which never
; overflowed.  blitz2 1.95 and 2.10 refuse a literal with a point whose
; whole part is 8388608 or more, so the test runs in the port only.

!TestCase{printed}
  q.q=1
  NPrint q+2147483648.00002
  NPrint q+2147483648.5
  NPrint q*2147483648.00002
  NPrint q*2147483648.5
  NPrint q-2147483648.00002
  NPrint q-2147483648.5
  NPrint q+70368744177664.5
  NPrint q+70368744177665
  NPrint q+3000000000.00002
  NPrint q+3000000000.5
  NPrint 100000000000.00002-q
  NPrint 100000000000.5-q
!EndTestCase

!TestCase{destinations}
  q.q=1
  l.l=q+2147483648.00002
  !CheckEq{l,-2147483647,"long"}
  l=q+2147483648.5
  !CheckEq{l,-2147483647,"long_half"}
  l=q-2147483648.00002
  !CheckEq{l,-2147483648,"long_sub"}
  r.q=q+2147483648.00002
  !CheckEq{Peek.l(&r),65537,"quick"}
  r=q+2147483648.5
  !CheckEq{Peek.l(&r),98304,"quick_half"}
  f.f=q+2147483648.00002
  !CheckFltNear{f,2147483648.0,1,"float"}
  f=q+2147483648.5
  !CheckFltNear{f,2147483648.0,1,"float_half"}
!EndTestCase

!TestCase{comparisons}
  ; = and <> here; < and > of a Quick with such a constant are in
  ; expr-quick-cmp-fraction-const-big (#1317)
  q.q=1
  c.l=0
  If q=2147483648.00002 Then c=1
  !CheckEq{c,0,"eq"}
  If q<>100000000000.00002 Then c=c+2
  !CheckEq{c,2,"ne"}
  If q<>2147483648.5 Then c=c+4
  !CheckEq{c,6,"ne_half"}
!EndTestCase
