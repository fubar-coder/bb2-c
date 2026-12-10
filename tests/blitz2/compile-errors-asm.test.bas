; compile-errors-asm - compile errors of the inline assembler: the operand checks of instructions; the
; data sources of compile-errors-asm.test/ (asserted in the .toml). The case compiles correct
; instructions.
; Correct: each compile reports its error.
!TestCase{asm_ok}
  r.l=0
  GetReg d0,3
  ADDQ #2,d0
  PutReg d0,r
  !CheckEq{r,5,"addq"}
!EndTestCase
