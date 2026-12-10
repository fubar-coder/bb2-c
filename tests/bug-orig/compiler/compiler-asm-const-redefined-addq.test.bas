; compiler-asm-const-redefined-addq (#1362) - ADDQ with a #constant that is
; 1 at the line and redefined later as 9: the original checks the value at
; the end of the pass, the last one, and refuses the line with "Illegal
; Immediate Value".
; Correct (decided 2026-12-10): the value at the line, 1.
DEFTYPE .l
!TestCase{quick_add}
  #k=1
  MOVEQ #0,d0 : ADDQ.l #k,d0 : PutReg d0,z
  #k=9
  !CheckEq{z,1,"value"}
!EndTestCase
