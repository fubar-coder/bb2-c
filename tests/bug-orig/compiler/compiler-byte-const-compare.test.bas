; compiler-byte-const-compare (#978) - a byte variable is fetched with
; ext.w ($90 becomes $FF90), a constant from 128 to 255 is taken as a
; positive word ($0090), and cmp.w compares the two: the comparison with
; the constant never matches, on either side of the operator.
; Correct: a.b=$90 equals $90 (as it equals -112), $90 equals a, a is not
; different from 144; the assignment of 200 to a byte stays -56; the
; ordering comparisons stay mathematical: a<200 is true for a=$90 (-112)
; and for a=0.
!TestCase{byte_const}
  a.b=$90
  r.l=(a=$90)
  !CheckEq{r,-1,"eq_hex"}
  r=(a=-112)
  !CheckEq{r,-1,"eq_negative"}
  r=($90=a)
  !CheckEq{r,-1,"const_left"}
  r=(a<>144)
  !CheckEq{r,0,"not_different"}
  r=(a<200)
  !CheckEq{r,-1,"less_negative"}
  a=0
  r=(a<200)
  !CheckEq{r,-1,"less_zero"}
  c.b=200
  r=c
  !CheckEq{r,-56,"assign_200"}
!EndTestCase

; The same with the constant 200 (a value from 128 to 255 that does not fit
; a Byte) written as a decimal or as a #name constant, on the left of the
; comparison: 200 equals b=200 (which holds -56), is not different from it.
#kb=200
!TestCase{byte_const_200_left}
  b.b=200
  r.l=(200=b)
  !CheckEq{r,-1,"decimal_equal"}
  r=(200<>b)
  !CheckEq{r,0,"decimal_different"}
  r=(#kb=b)
  !CheckEq{r,-1,"named_equal"}
  r=0 : If #kb=b Then r=-1
  !CheckEq{r,-1,"named_if"}
!EndTestCase

; The same rule for a folded value (a constant expression whose value is
; 128 to 255): `a=$80+$10` like `a=$90`, on either side, `=` and `<>`, in
; an If; the ordering comparisons stay mathematical; a fold of 127 or 256
; is no such byte; arithmetic keeps the value 144.
!TestCase{byte_const_fold}
  a.b=$90
  r.l=(a=$80+$10)
  !CheckEq{r,-1,"eq_add"}
  r=(a=$100-$70)
  !CheckEq{r,-1,"eq_sub"}
  r=(a=(-$70 AND $FF))
  !CheckEq{r,-1,"eq_and"}
  r=($80+$10=a)
  !CheckEq{r,-1,"left_add"}
  r=($100-$70=a)
  !CheckEq{r,-1,"left_sub"}
  r=(a<>$80+$10)
  !CheckEq{r,0,"ne_add"}
  r=($80+$10<>a)
  !CheckEq{r,0,"ne_left"}
  r=0 : If a=$80+$10 Then r=-1
  !CheckEq{r,-1,"if_eq"}
  r=0 : If $80+$10=a Then r=-1
  !CheckEq{r,-1,"if_left"}
  r=0 : If a<>$80+$10 Then r=-1
  !CheckEq{r,0,"if_ne"}
  r=(a<$80+$48)
  !CheckEq{r,-1,"less_fold"}
  r=($80+$48>a)
  !CheckEq{r,-1,"greater_left"}
  x.w=a+($80+$10)
  !CheckEq{x,32,"arith_fold"}
  b.b=127
  r=(b=$70+$0F)
  !CheckEq{r,-1,"fold_127"}
  c.b=0
  r=(c=$80+$80)
  !CheckEq{r,0,"fold_256"}
  r=(c<>$80+$80)
  !CheckEq{r,-1,"fold_256_ne"}
!EndTestCase
