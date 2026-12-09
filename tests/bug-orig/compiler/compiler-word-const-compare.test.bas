; compiler-word-const-compare (#1298) - a word value compared as a Long is
; sign-extended with ext.l ($9000 becomes $FFFF9000), a constant from 32768
; to 65535 does not fit a signed Word and is taken as a positive Long
; ($00009000), and cmp.l compares the two: the comparison with the constant
; never matches, on either side of the operator. The Word counterpart of
; #978 (compiler-byte-const-compare).
; Correct: w.w=$9000 equals $9000 (as it equals -28672), $9000 equals w, w
; is not different from 36864; the ordering comparisons stay mathematical
; (w<40000 is true, w>32767 is false for w=-28672); arithmetic keeps the
; value 36864.
!TestCase{word_const}
  w.w=$9000
  r.l=(w=$9000)
  !CheckEq{r,-1,"eq_hex"}
  r=(w=36864)
  !CheckEq{r,-1,"eq_dec"}
  r=(w=-28672)
  !CheckEq{r,-1,"eq_negative"}
  r=($9000=w)
  !CheckEq{r,-1,"const_left"}
  r=(36864=w)
  !CheckEq{r,-1,"const_left_dec"}
  r=(w<>$9000)
  !CheckEq{r,0,"ne_hex"}
  r=($9000<>w)
  !CheckEq{r,0,"ne_left"}
  r=(w<>36864)
  !CheckEq{r,0,"ne_dec"}
  r=0 : If w=$9000 Then r=-1
  !CheckEq{r,-1,"if_eq"}
  r=0 : If $9000=w Then r=-1
  !CheckEq{r,-1,"if_left"}
  r=0 : If w<>$9000 Then r=-1
  !CheckEq{r,0,"if_ne"}
  r=0 : If w=-28672 Then r=-1
  !CheckEq{r,-1,"if_negative"}
  r=(w<40000)
  !CheckEq{r,-1,"less_40000"}
  r=(w>32767)
  !CheckEq{r,0,"greater_32767"}
  r=($9000>w)
  !CheckEq{r,-1,"greater_left"}
  x.l=w+$9000
  !CheckEq{x,8192,"arith"}
  v.w=$9000
  r=v
  !CheckEq{r,-28672,"assign_word"}
!EndTestCase

; The same with a #name constant and with folded values (a constant
; expression whose value is 36864): on either side, `=` and `<>`, in an If;
; a fold of 32767 is a Word value, a fold of 65536 is no such word.
#kw=$9000
!TestCase{word_const_fold}
  w.w=$9000
  r.l=(w=#kw)
  !CheckEq{r,-1,"named_eq"}
  r=(#kw=w)
  !CheckEq{r,-1,"named_left"}
  r=(w<>#kw)
  !CheckEq{r,0,"named_ne"}
  r=0 : If w=#kw Then r=-1
  !CheckEq{r,-1,"named_if"}
  r=(w=$8000+$1000)
  !CheckEq{r,-1,"eq_add"}
  r=(w=$A000-$1000)
  !CheckEq{r,-1,"eq_sub"}
  r=(w=($9000 AND $FFFF))
  !CheckEq{r,-1,"eq_and"}
  r=($8000+$1000=w)
  !CheckEq{r,-1,"left_add"}
  r=(w<>$8000+$1000)
  !CheckEq{r,0,"ne_add"}
  r=($8000+$1000<>w)
  !CheckEq{r,0,"ne_left"}
  r=0 : If w=$8000+$1000 Then r=-1
  !CheckEq{r,-1,"if_eq"}
  r=0 : If $A000-$1000=w Then r=-1
  !CheckEq{r,-1,"if_left"}
  r=(w<$8000+$1E40)
  !CheckEq{r,-1,"less_fold"}
  b.w=32767
  r=(b=$7000+$0FFF)
  !CheckEq{r,-1,"fold_32767"}
  c.w=0
  r=(c=$8000+$8000)
  !CheckEq{r,0,"fold_65536"}
  r=(c<>$8000+$8000)
  !CheckEq{r,-1,"fold_65536_ne"}
!EndTestCase

; The same for a whole constant written with a point (36864.0,
; 36863.5+0.5, 18432*2.0, 3.6864E4): it is the word it stands for, on
; either side, `=` and `<>`, in a Long and a Quick destination and in an
; If; 36864.5 is no whole value and $19000 is no word value: neither
; matches.
!TestCase{word_const_point}
  w.w=$9000
  r.l=(w=36864.0)
  !CheckEq{r,-1,"eq_point"}
  r=(36864.0=w)
  !CheckEq{r,-1,"eq_point_left"}
  r=(w<>36864.0)
  !CheckEq{r,0,"ne_point"}
  r=(36864.0<>w)
  !CheckEq{r,0,"ne_point_left"}
  r=(w=36863.5+0.5)
  !CheckEq{r,-1,"eq_fold_sum"}
  r=(w=18432*2.0)
  !CheckEq{r,-1,"eq_fold_mul"}
  r=(w=3.6864E4)
  !CheckEq{r,-1,"eq_exponent"}
  r=(3.6864E4=w)
  !CheckEq{r,-1,"eq_exponent_left"}
  r=0 : If w=36864.0 Then r=-1
  !CheckEq{r,-1,"if_eq"}
  r=0 : If w<>36864.0 Then r=-1
  !CheckEq{r,0,"if_ne"}
  rq.q=(w=36864.0)
  r=rq
  !CheckEq{r,-1,"quick_eq"}
  r=(w=36864.5)
  !CheckEq{r,0,"control_half"}
  r=(w<>36864.5)
  !CheckEq{r,-1,"control_half_ne"}
  r=(w=$19000)
  !CheckEq{r,0,"control_19000"}
  r=(w<40000.0)
  !CheckEq{r,-1,"less_point"}
  b.w=32767
  r=(b=32767.0)
  !CheckEq{r,-1,"point_32767"}
  c.w=0
  r=(c=65536.0)
  !CheckEq{r,0,"point_65536"}
!EndTestCase

; Whatever surrounds the comparison of the word value with the constant:
; a Word, Quick or Float destination, a parameter, an array element, a
; field, a Word function result, Peek.w, a loop's Until and While (bounded
; by a count: the original does not leave them).
NEWTYPE .wst
  b.b
  w.w
End NEWTYPE
Function.w fword{}
  Function Return $9000
End Function
Function.l fpar{p.l}
  Function Return p
End Function
!TestCase{word_const_around}
  w.w=$9000
  xw.w=(w=$9000)
  r.l=xw
  !CheckEq{r,-1,"word_dest"}
  rq.q=(w=$9000)
  r=rq
  !CheckEq{r,-1,"quick_dest"}
  rf.f=(w=$9000)
  r=rf
  !CheckEq{r,-1,"float_dest"}
  rf=(w<>$9000)
  r=rf
  !CheckEq{r,0,"float_dest_ne"}
  r=fpar{w=$9000}
  !CheckEq{r,-1,"parameter"}
  Dim aw.w(3)
  aw(1)=$9000
  r=(aw(1)=$9000)
  !CheckEq{r,-1,"array_element"}
  r=($9000=aw(1))
  !CheckEq{r,-1,"array_element_left"}
  r=(aw(1)=36864.0)
  !CheckEq{r,-1,"array_element_point"}
  DEFTYPE .wst s
  s\w=$9000
  r=(s\w=$9000)
  !CheckEq{r,-1,"field"}
  r=(s\w=36864.0)
  !CheckEq{r,-1,"field_point"}
  r=(fword{}=$9000)
  !CheckEq{r,-1,"function_result"}
  r=($9000<>fword{})
  !CheckEq{r,0,"function_result_ne"}
  r=(fword{}=36864.0)
  !CheckEq{r,-1,"function_result_point"}
  r=(Peek.w(&w)=$9000)
  !CheckEq{r,-1,"peek"}
  r=(Peek.w(&w)=36864.0)
  !CheckEq{r,-1,"peek_point"}
  n.l=0 : w=-28700
  Repeat
    w+1 : n+1
  Until w=$9000 OR n>300
  !CheckEq{n,28,"until_count"}
  n=0 : w=-28700
  Repeat
    w+1 : n+1
  Until 36864.0=w OR n>300
  !CheckEq{n,28,"until_point"}
  n=0 : w=-28700
  While w<>$9000 AND n<=300
    w+1 : n+1
  Wend
  !CheckEq{n,28,"while_count"}
!EndTestCase

; The boundaries: 32767 is a Word value, 32768 and 65535 stand for the
; words $8000 and $FFFF, 65536 is no word value; -28672 matches before and
; after the fix.
!TestCase{word_const_bounds}
  w.w=32767
  r.l=(w=32767)
  !CheckEq{r,-1,"eq_32767"}
  w=-32768
  r=(w=32768)
  !CheckEq{r,-1,"eq_32768"}
  r=(w=$8000)
  !CheckEq{r,-1,"eq_8000"}
  w=-1
  r=(w=65535)
  !CheckEq{r,-1,"eq_65535"}
  r=($FFFF=w)
  !CheckEq{r,-1,"eq_ffff_left"}
  r=(w=-1)
  !CheckEq{r,-1,"eq_minus1"}
  w=0
  r=(w=65536)
  !CheckEq{r,0,"eq_65536"}
  r=(w<>65536)
  !CheckEq{r,-1,"ne_65536"}
!EndTestCase

; The interactions with #978 and the Long controls: a byte compared with
; $FF90 or 36864 never matches (no byte value); a word compared with 200
; or 144 is mathematical (w=-112 is not 144); a Long compared with a
; constant from 2147483648 to 4294967295 is its bit pattern.
!TestCase{word_const_other}
  a.b=$90
  r.l=(a=$FF90)
  !CheckEq{r,0,"byte_ff90"}
  r=(a=36864)
  !CheckEq{r,0,"byte_36864"}
  w.w=200
  r=(w=200)
  !CheckEq{r,-1,"word_200"}
  w=-112
  r=(w=$90)
  !CheckEq{r,0,"word_90"}
  l.l=$90000000
  r=(l=$90000000)
  !CheckEq{r,-1,"long_hex"}
  r=(l=2415919104)
  !CheckEq{r,-1,"long_dec"}
  r=($90000000<>l)
  !CheckEq{r,0,"long_ne_left"}
!EndTestCase

; A whole value written with a point beside a byte, word or long value in
; any comparison is the whole constant of that value, not a Float: the
; ordering comparisons stay mathematical (w<36864.0 is true for every
; word), l=100000.0 is l=100000; in arithmetic the constant keeps its
; value.  The original compares these in Float, with the same results.
!TestCase{point_whole}
  w.w=$9000
  r.l=(w<36864.0)
  !CheckEq{r,-1,"less_36864"}
  r=(w>=-32768.0)
  !CheckEq{r,-1,"greater_equal_min"}
  r=(w<=-28672.0)
  !CheckEq{r,-1,"less_equal_negative"}
  r=(w=-28672.0)
  !CheckEq{r,-1,"eq_negative_point"}
  a.b=$90
  r=(a<40000.0)
  !CheckEq{r,-1,"byte_less"}
  l.l=100000
  r=(l=100000.0)
  !CheckEq{r,-1,"long_eq"}
  r=(l<100000.0)
  !CheckEq{r,0,"long_less"}
  r=(100000.0>l)
  !CheckEq{r,0,"long_greater_left"}
  r=(l<>100000.0)
  !CheckEq{r,0,"long_ne"}
  x.l=w+36864.0
  !CheckEq{x,8192,"arith"}
  r=(w=36864.5)
  !CheckEq{r,0,"half"}
!EndTestCase
