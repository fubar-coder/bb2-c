; select-case-const-exact (#1238, #1302) - the Cases beside those of
; select-case-const that stay compared exactly: a constant that is no
; byte value under a Byte Select ($FF90), a Case with a fraction (144.5,
; 36864.5) and one that is no word value under a Word Select (65536).
; blitz2 1.95 and 2.10 match each of them (they convert each Case to the
; type of the Select value: #1238), so the test runs only on the port.
; Correct: no Case below matches; r is 1 for a match, 2 for Default.
!TestCase{exact}
  a.b=$90 : r.w=0
  Select a
    Case $FF90 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"byte_ff90"}
  Select a
    Case 144.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"byte_half"}
  w.w=$9000
  Select w
    Case 36864.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_half"}
  w=0
  Select w
    Case 65536 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_65536"}
!EndTestCase
