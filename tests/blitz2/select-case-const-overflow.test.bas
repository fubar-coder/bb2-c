; select-case-const-overflow (#1302) - with runtime error checking and
; overflow checking on, a Case of a whole constant from 128 to 255 under a
; Byte Select (32768 to 65535 under a Word Select) is the byte or word it
; stands for and matches, also when the constant is written with a
; constant maker ~expr~.  blitz2 1.95 and 2.10 convert the Case to the
; Select's type at run time and stop with "OverFlow Error"; the port
; writes the Case as the byte or word (decided 2026-12-10).  The nested
; constant evaluation of a ~expr~ cleared that note before the Case's own
; evaluation ended, so Case ~144~ was converted at run time too and gave
; "OverFlow Error" where Case $90 matched.
; Correct: each Case below matches; r is 1 for a match, 2 for Default.
!TestCase{byte_literal}
  a.b=-112 : r.w=0
  Select a
    Case $90 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{byte_cmake}
  a.b=-112 : r.w=0
  Select a
    Case ~144~ : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{byte_cmake_digits}
  a.b=-112 : r.w=0
  Select a
    Case 1~44~ : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{byte_cmake_fold}
  a.b=-112 : r.w=0
  Select a
    Case ~100~+44 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{byte_cmake_point}
  a.b=-112 : r.w=0
  Select a
    Case ~100~.5+43.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{word_literal}
  w.w=-28672 : r.w=0
  Select w
    Case $9000 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
!TestCase{word_cmake}
  w.w=-28672 : r.w=0
  Select w
    Case ~36864~ : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"match"}
!EndTestCase
