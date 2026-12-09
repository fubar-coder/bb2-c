; select-case-const (#1302) - a Case of a whole constant from 128 to 255
; under a Byte Select, and from 32768 to 65535 under a Word Select (a
; literal, a #name constant, a fold, a whole value written with a point),
; is the byte or word it stands for and matches, as in blitz2 1.95 and
; 2.10: they convert each Case to the type of the Select value.  The fix
; of #1238 (each Case compared exactly, in the wider of the two types)
; compared such a Case with the sign-extended value of the Select, so it
; never matched.  The Cases that stay exact (#1238): select-case-const-exact.
; Correct: each Case below matches; r is 1 for a match, 2 for Default, 3
; for the next Case.
#kb=200
#kw=$9000
!TestCase{byte_case}
  a.b=$90 : r.w=0
  Select a
    Case $90 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"hex"}
  Select a
    Case 144.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"point"}
  Select a
    Case $80+$10 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"fold"}
  Select a
    Case -112 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"negative"}
  b.b=200
  Select b
    Case 200 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"dec_200"}
  Select b
    Case #kb : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"named"}
  b=-1
  Select b
    Case 255 : r=1
    Case -1 : r=3
    Default : r=2
  End Select
  !CheckEq{r,1,"before_minus1"}
  c.b=5
  Select c
    Case 5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"small"}
!EndTestCase

!TestCase{word_case}
  w.w=$9000 : r.w=0
  Select w
    Case $9000 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"hex"}
  Select w
    Case 36864 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"dec"}
  Select w
    Case #kw : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"named"}
  Select w
    Case $8000+$1000 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"fold"}
  Select w
    Case 36864.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"point"}
  Select w
    Case -28672 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"negative"}
  w=-1
  Select w
    Case 65535 : r=1
    Case -1 : r=3
    Default : r=2
  End Select
  !CheckEq{r,1,"before_minus1"}
!EndTestCase
