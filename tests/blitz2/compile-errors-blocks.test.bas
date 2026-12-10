; compile-errors-blocks - compile errors of the block structure: the data sources of compile-errors-
; blocks.test/ each end a compile with one message at a line (asserted in compile-errors-
; blocks.test.toml): a block closed without its opener, an opener without its closer at the end of the
; source, a name or an interrupt number refused. The case here compiles the correct forms.
; Correct: each compile reports its error; the case gives the values of the correct blocks.
!TestCase{blocks_ok}
  s.l=0
  For i.l=1 To 3 : s+i : Next
  !CheckEq{s,6,"for"}
  n.l=0 : Repeat : n+1 : Until n=2
  !CheckEq{n,2,"repeat"}
  Select s : Case 6 : r.l=1 : Default : r=0 : End Select
  !CheckEq{r,1,"select"}
  While n>0 : n-1 : Wend
  !CheckEq{n,0,"while"}
!EndTestCase
