; compile-errors-blocksize - compile errors of the block size limits: a block of a branch that is too
; large for its 16 bit distance (Case, If, While, For), and a NewType too big; the data sources of
; compile-errors-blocksize.test/ (asserted in the .toml). The case compiles a smaller block.
; Correct: each compile reports its error.
!TestCase{small_blocks}
  a.l=1 : r.l=0
  If a : Dcb.b 100,0 : r=1 : End If
  !CheckEq{r,1,"if"}
!EndTestCase
