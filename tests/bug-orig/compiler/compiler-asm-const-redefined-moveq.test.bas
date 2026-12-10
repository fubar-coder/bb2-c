; compiler-asm-const-redefined-moveq (#1362) - MOVEQ with a #constant that
; fits into a byte at the line and is redefined later with a value that
; does not: the original checks the value at the end of the pass, the last
; one (300), and refuses the line with "Illegal Displacement".
; Correct (decided 2026-12-10): the value at the line, 1.
DEFTYPE .l
!TestCase{quick_move}
  #k=1
  MOVEQ #k,d0 : PutReg d0,z
  #k=300
  !CheckEq{z,1,"value"}
!EndTestCase
