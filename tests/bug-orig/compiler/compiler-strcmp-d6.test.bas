; compiler-strcmp-d6 - #1457: a string comparison whose left string is evaluated
; at d6 (regat 6: a comparison nested that deep, or an argument from the
; 7th on that is passed in a register): getelement saves d6 on the stack
; around the right string, behind the left length, and its restore pops
; the right string's length instead; strcomp then takes the saved d6 as
; the right length.
; Both strings are in the work area here: the right one is the result of a
; Function, so the left one is copied before the call.  A string read in its
; own memory leaves nothing on the stack.
; Correct: the comparison gives -1 for equal strings and 0 for different
; ones at every depth.
DEFTYPE .l
Function$ same{p$}
  Function Return p$
End Function
!TestCase{string_comparison_depth}
  a$="abc" : b$="abc" : c$="abd"
  r=1+(2+(3+(4+(5+(a$=same{b$}))))) : !CheckEq{r,14,"d5_equal"}
  r=1+(2+(3+(4+(5+(6+(a$=same{b$})))))) : !CheckEq{r,20,"d6_equal"}
  r=1+(2+(3+(4+(5+(6+(a$=same{c$})))))) : !CheckEq{r,21,"d6_different"}
  r=1+(2+(3+(4+(5+(6+(a$<same{c$})))))) : !CheckEq{r,20,"d6_less"}
!EndTestCase
