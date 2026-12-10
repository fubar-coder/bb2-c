; select-case-cmake (#1358) - a Case that begins with a constant maker
; ~expr~ and has a second one later: Case ~1~~2~ is Case 12. The port
; evaluated such a Case and then read it a second time (#1238: in the
; Select's type) from the text buffer of the constant maker, which the
; second ~expr~ had overwritten: Case ~1~~2~ compared with 2.
; Correct: the Case is the number its text gives, under a Select of every
; type; an operation of constant makers and a single one as before.
DEFTYPE .l
#k = 7

; r: 1 the Case matched, 2 Default
!TestCase{case_start}
  vb.b = 12 : r = 0
  Select vb
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"byte_12"}
  vb = 2
  Select vb
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,2,"byte_2"}
  vw.w = 12
  Select vw
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"word_12"}
  vw = 2
  Select vw
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,2,"word_2"}
  vw = 22
  Select vw
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,2,"word_22"}
  vl.l = 123
  Select vl
    Case ~1~~2~~3~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"long_123"}
  vq.q = 12
  Select vq
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"quick_12"}
  vq = 1.5
  Select vq
    Case ~1~.~5~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"quick_1_5"}
  vf.f = 12
  Select vf
    Case ~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"float_12"}
  vb = $80
  Select vb
    Case ~12~~8~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"byte_128"}
  vl = 72
  Select vl
    Case ~#k~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"long_named_72"}
!EndTestCase

!TestCase{case_inside}
  vw.w = 12 : r = 0
  Select vw
    Case 1~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"digit_const"}
  vw = -12
  Select vw
    Case -~1~~2~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"negative"}
  vw = 6
  Select vw
    Case ~5~+~1~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"sum"}
  vb.b = $90
  Select vb
    Case ~100~+~44~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"byte_sum_144"}
  vw = 1
  Select vw
    Case ~1~ : r = 1
    Default : r = 2
  End Select
  !CheckEq{r,1,"single"}
!EndTestCase
