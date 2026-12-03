; literal-q48-const-whole (#1250) - a whole constant from 2147483648 up to
; 2^47-1 beside a Quick-class operand of + - * / or Mod, in a comparison
; with one, or as a Case of a 48.16 Select is a 48.16 constant of its
; written value (spec compiler/expression-types, "A whole constant beyond
; the Long range beside a Quick is a 48.16 constant"); r.l=q*5368709117
; is the 48.16 product converted as the variable form (rounded down, the
; low 32 bits).  The original wraps such a constant or refuses it
; (9999999999: "Numeric Over Flow").
; Correct: the values of the spec's scenarios.
!TestCase{beside_a_quick}
  q=0.25
  r.l=q*5368709117
  !CheckEq{r,1342177279,"r_product"}
  r2.l=q*2147483648
  !CheckEq{r2,536870912,"r2_product"}
  q=1
  r3.l=q*-5368709117
  !CheckEq{r3,-1073741821,"r3_negative"}
  r4.l=q*9999999999
  !CheckEq{r4,1410065407,"r4_shift_overflow"}
!EndTestCase

!TestCase{comparison}
  l.l=65536 : q2=1 : rl.l=0
  If l*q2*65536=4294967296 Then rl=1
  !CheckEq{rl,1,"if_equal"}
!EndTestCase

!TestCase{case_of_a_48_16_select}
  lb.l=2147483647 : q=2.5 : k.l=0 : acc.l=0
  Select lb*q+k
    Case 5368709117.5 : acc=1
    Case 5368709117 : acc=2
    Default : acc=3
  End Select
  !CheckEq{acc,1,"first_case"}
  q=2 : k=1073741823
  Select lb*q+k
    Case 5368709117.5 : acc=1
    Case 5368709117 : acc=2
    Default : acc=3
  End Select
  !CheckEq{acc,2,"whole_case"}
!EndTestCase
