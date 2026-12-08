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

; The same for a whole constant written with a point (144.0, 143.5+0.5,
; 72*2.0, 1.44E2): it is the byte it stands for, on either side, `=` and
; `<>`, in a Long, a Quick and a Float destination and in an If; 144.5 is
; no whole value and $FF90 is no byte value from 128 to 255: neither matches
; the byte $90.
!TestCase{byte_const_point}
  a.b=$90
  r.l=(a=144.0)
  !CheckEq{r,-1,"eq_point"}
  r=(144.0=a)
  !CheckEq{r,-1,"eq_point_left"}
  r=(a<>144.0)
  !CheckEq{r,0,"ne_point"}
  r=(144.0<>a)
  !CheckEq{r,0,"ne_point_left"}
  r=(a=143.5+0.5)
  !CheckEq{r,-1,"eq_fold_sum"}
  r=(143.5+0.5=a)
  !CheckEq{r,-1,"eq_fold_sum_left"}
  r=(a=72*2.0)
  !CheckEq{r,-1,"eq_fold_mul"}
  r=(72*2.0<>a)
  !CheckEq{r,0,"ne_fold_mul_left"}
  r=(a=1.44E2)
  !CheckEq{r,-1,"eq_exponent"}
  r=(1.44E2=a)
  !CheckEq{r,-1,"eq_exponent_left"}
  r=(a=144.0+0)
  !CheckEq{r,-1,"eq_point_plus_0"}
  r=0 : If a=144.0 Then r=-1
  !CheckEq{r,-1,"if_eq"}
  r=0 : If 144.0=a Then r=-1
  !CheckEq{r,-1,"if_eq_left"}
  r=0 : If a<>144.0 Then r=-1
  !CheckEq{r,0,"if_ne"}
  r=0 : If a=143.5+0.5 Then r=-1
  !CheckEq{r,-1,"if_fold"}
  rq.q=(a=144.0)
  r=rq
  !CheckEq{r,-1,"quick_eq"}
  rq=(144.0<>a)
  r=rq
  !CheckEq{r,0,"quick_ne_left"}
  rq=(a=72*2.0)
  r=rq
  !CheckEq{r,-1,"quick_fold"}
  r=(a=144.5)
  !CheckEq{r,0,"control_half"}
  r=(a<>144.5)
  !CheckEq{r,-1,"control_half_ne"}
  r=(a=$FF90)
  !CheckEq{r,0,"control_ff90"}
  r=(a<>$FF90)
  !CheckEq{r,-1,"control_ff90_ne"}
  r=(a<200.0)
  !CheckEq{r,-1,"less_point"}
  b.b=127
  r=(b=127.0)
  !CheckEq{r,-1,"point_127"}
  c.b=0
  r=(c=256.0)
  !CheckEq{r,0,"point_256"}
!EndTestCase

; Whatever surrounds the comparison of the byte value with the constant:
; a Quick or a Float destination, an array element, a field, a Byte function
; result, Peek.b, a loop's Until (bounded by a count: the original does not leave it).
NEWTYPE .bst
  w.w
  b.b
End NEWTYPE
Function.b fbyte{}
  Function Return $90
End Function
!TestCase{byte_const_around}
  a.b=$90
  rq.q=(a=$90)
  r.l=rq
  !CheckEq{r,-1,"quick_dest"}
  rf.f=(a=$90)
  r=rf
  !CheckEq{r,-1,"float_dest"}
  rf=(a<>$90)
  r=rf
  !CheckEq{r,0,"float_dest_ne"}
  Dim ab.b(3)
  ab(1)=$90
  r=(ab(1)=$90)
  !CheckEq{r,-1,"array_element"}
  r=($90=ab(1))
  !CheckEq{r,-1,"array_element_left"}
  r=(ab(1)=144.0)
  !CheckEq{r,-1,"array_element_point"}
  DEFTYPE .bst s
  s\b=$90
  r=(s\b=$90)
  !CheckEq{r,-1,"field"}
  r=(s\b=144.0)
  !CheckEq{r,-1,"field_point"}
  r=(fbyte{}=$90)
  !CheckEq{r,-1,"function_result"}
  r=($90<>fbyte{})
  !CheckEq{r,0,"function_result_ne"}
  r=(fbyte{}=144.0)
  !CheckEq{r,-1,"function_result_point"}
  r=(Peek.b(&a)=$90)
  !CheckEq{r,-1,"peek"}
  r=(Peek.b(&a)=144.0)
  !CheckEq{r,-1,"peek_point"}
  n.l=0 : a=0
  Repeat
    a+1 : n+1
  Until a=$90 OR n>300
  !CheckEq{n,144,"until_count"}
  n=0 : a=0
  Repeat
    a+1 : n+1
  Until 144.0=a OR n>300
  !CheckEq{n,144,"until_point"}
!EndTestCase
