; select-case-exact (#1238) - Select/Case compares the exact values of both
; sides, in the wider of the two types, as a comparison does (spec
; compiler/expression-types, "Comparisons compare the full value").
; The original converts each Case to the type of the Select value before
; the comparison: a whole Select cuts a Case's fraction (Case 3.5 and
; Case 3.7 match w=3) and wraps a wider value (Case l with l=70003 matches
; w=4467), and a Case is computed under the Select's type as a destination
; (Case l/3 under a Float Select keeps the fraction); the same comparison in
; an If is exact.  Its values are the declared deviations.
; Correct: every Case compared exactly; r is 1 for a match, 2 for Default.
; A whole constant from 128 to 255 under a Byte Select (Case 255 with
; b=-1) is the byte it stands for and matches, as in the original
; (#1302, select-case-const).
!TestCase{fraction}
  w.w=3 : l.l=3 : f.f=3.5 : r.w=0
  Select w
    Case 3.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_point"}
  Select w
    Case 3.7 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_point_up"}
  Select w
    Case f : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_float"}
  Select l
    Case 3.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"long_point"}
  r=0
  If w=3.5 Then r=1
  !CheckEq{r,0,"if_word_point"}
!EndTestCase

!TestCase{wider}
  w.w=4467 : l.l=70003 : b.b=44 : v.w=300 : r.w=0
  Select w
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_long"}
  Select b
    Case v : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"byte_word"}
  b=-1
  Select b
    Case 255 : r=1
    Case -1 : r=3
    Default : r=2
  End Select
  !CheckEq{r,1,"byte_255"}
  q.q=3 : l=65539
  Select q
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"quick_long"}
!EndTestCase

; (Case l/3.0 is the Float 3.333..., Case 10/3.0 the Quick 3.333...: its
; constant 3.0 has a point, so it is no whole number, #1231)
!TestCase{quotient}
  l.l=10 : r.w=0
  Select l/3
    Case l/3.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"long_quotient"}
  Select l/3
    Case 10/3.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"long_quotient_const"}
  f.f=10/3.0
  Select f
    Case l/3 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"float_quotient"}
  q.q=1.75 : two.l=2 : w.w=3
  Select w
    Case q*two : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_wide"}
!EndTestCase

; the Cases whose values are equal match, as in the original
!TestCase{equal}
  w.w=3 : l.l=3 : b.b=-1 : q.q=3 : f.f=3 : r.w=0
  Select w
    Case 2 : r=3
    Case 3 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_const"}
  Select w
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_long"}
  Select w
    Case q : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_quick"}
  Select w
    Case f : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_float"}
  Select b
    Case -1 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"byte_const"}
  Select b
    Case w-4 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"byte_word"}
  Select l
    Case 200 : r=3
    Case w : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"long_word"}
  Select q
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"quick_long"}
  Select q
    Case 3 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"quick_const"}
  Select f
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"float_long"}
  q=1.5 : two.l=2
  Select w
    Case q*two : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_wide"}
  l=100000
  Select l
    Case 100000 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"long_const"}
  s$="ab"
  Select s$
    Case "ab" : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"string"}
!EndTestCase
