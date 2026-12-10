; compiler-asm-cmake-operand-label (#1356) - two LEA operands that start
; with a constant maker ~expr~ and use a forward label: asmconst keeps a
; pointer into cmakebuff for both (see compiler-asm-cmake-operand), and
; asmfixer evaluates both at the end of the pass from the text of the last
; ~expr~ read, here the second operand's, followed by the rest of its line:
; the first LEA gets the second one's label.
; Correct: each operand keeps its own text, ~2~+tb-2 is tb.
DEFTYPE .l

!TestCase{forward_label}
  r = 0
  LEA ~2~+tb-2(pc),a0
  MOVEQ #0,d0
  MOVE.b (a0),d0
  PutReg d0,r
  r2 = 0
  LEA ~2~+tc-2(pc),a0
  MOVEQ #0,d0
  MOVE.b (a0),d0
  PutReg d0,r2
  Goto o1
tb:
  Dc.b 41,42
tc:
  Dc.b 43,44
o1:
  !CheckEq{r,41,"first"}
  !CheckEq{r2,43,"second"}
!EndTestCase
