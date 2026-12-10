; literal-cmake-digits (#1360) - a constant maker ~expr~ puts the decimal
; text of its value into the line, also in the middle of a number: 1~2~ is
; the number 12, ~1~~2~ too. The port computed the constant while the
; number fetch held the digits read so far in its own variables, which the
; constant's evaluation overwrote (1~2~ was 22, 1.~5~ the whole number 5,
; 1e~2~ a wrong Float).
; Correct: the digits of the line and those of every ~expr~ make one
; number, in every statement.
DEFTYPE .l
#k = 7

!TestCase{whole}
  x = 1~2~
  !CheckEq{x,12,"digit_const"}
  x = ~1~~2~
  !CheckEq{x,12,"const_const"}
  x = ~1~~2~~3~
  !CheckEq{x,123,"three_consts"}
  x = 1~0~0~0~
  !CheckEq{x,1000,"alternating"}
  x = -1~2~
  !CheckEq{x,-12,"negative"}
  x = 2*1~2~+1
  !CheckEq{x,25,"in_expression"}
  x = 1~#k~
  !CheckEq{x,17,"named_constant"}
  x = 1~$10~
  !CheckEq{x,116,"hex_inside"}
  w.w = 1~2~
  !CheckEq{w,12,"word"}
  r = 0
  If 1~2~ = 12 Then r = 1
  !CheckEq{r,1,"if_compare"}
!EndTestCase

!TestCase{fraction}
  q.q = 1.~5~
  !CheckQEq{q,1.5,"quick_fraction"}
  q = 1~2~.5
  !CheckQEq{q,12.5,"quick_whole"}
  q = 1.2~5~
  !CheckQEq{q,1.25,"quick_fraction_digit"}
  f.f = 1.~5~
  !CheckFltNear{f,1.5,0.001,"float_fraction"}
  f = 1~2~e1
  !CheckFltNear{f,120,0.001,"float_mantissa"}
  f = 1e~2~
  !CheckFltNear{f,100,0.001,"float_exponent"}
!EndTestCase
