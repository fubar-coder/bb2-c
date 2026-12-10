; const-fold-fallback-nested - a comparison of the fallback (#1351, spec
; compiler/expression-types, "A constant beyond the exact arithmetic is
; still folded"): U, 0.12345678*0.12345678*0.12345678, is a Float-class fold whose
; exact decimal value leaves 64 bits, so U<1 is compared by SPCmp as its
; variable form compares it.  The operands of a comparison are brought to
; their common type whatever its destination; its -1 or 0 then feeds the
; operators above it: a minus sign, NOT, + and AND, a bit operator in an
; If condition, a Float product.  The constant forms were refused
; ("Illegal Operator for Type"), only a comparison at the top of the
; constant had a value.  The data source div0-nested: the divisor
; (U<1)+1 is 0, "Division by Zero" (it was "Illegal Operator for Type").
; A bug of the port's extension, not of the original: blitz2 1.95 refuses
; each of these lines, div0-nested too, with "Numeric Over Flow"
; (measured), so the test runs on the port only.
; Correct: each constant form gives the value of its variable form.

!TestCase{minus}
  l1.l=-(0.12345678*0.12345678*0.12345678<1)
  a.f=0.12345678
  v1.l=-(a*a*a<1)
  !CheckEq{l1,v1,"l1"}
  !CheckEq{l1,1,"l1 value"}
!EndTestCase

!TestCase{bit_not}
  l2.l=NOT (0.12345678*0.12345678*0.12345678<1)
  a.f=0.12345678
  v2.l=NOT (a*a*a<1)
  !CheckEq{l2,v2,"l2"}
  !CheckEq{l2,0,"l2 value"}
!EndTestCase

!TestCase{plus}
  l3.l=(0.12345678*0.12345678*0.12345678<1)+1
  a.f=0.12345678
  v3.l=(a*a*a<1)+1
  !CheckEq{l3,v3,"l3"}
  !CheckEq{l3,0,"l3 value"}
!EndTestCase

!TestCase{bit_and}
  l4.l=(0.12345678*0.12345678*0.12345678<1) AND 5
  a.f=0.12345678
  v4.l=(a*a*a<1) AND 5
  !CheckEq{l4,v4,"l4"}
  !CheckEq{l4,5,"l4 value"}
!EndTestCase

!TestCase{if_and}
  If 0.12345678*0.12345678*0.12345678<1 AND 0.12345678*0.12345678*0.12345678>0 Then c5.l=-1 Else c5.l=0
  a.f=0.12345678
  If a*a*a<1 AND a*a*a>0 Then v5.l=-1 Else v5.l=0
  !CheckEq{c5,v5,"c5"}
  !CheckEq{c5,-1,"c5 value"}
!EndTestCase

!TestCase{float_product}
  f6.f=0.12345678*0.12345678*0.12345678*(0.12345678*0.12345678*0.12345678<1)
  a.f=0.12345678
  v6.f=a*a*a*(a*a*a<1)
  !CheckEq{Peek.l(&f6),Peek.l(&v6),"f6"}
  !CheckEq{Peek.l(&f6),$F6A293B7,"f6 value"}
!EndTestCase
