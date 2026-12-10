; compile-errors-blocksize-forward - a NewType whose forward field makes another type too big: the data source typebigfwd.bas.
; Correct: the data source's compile ends with its error; the case compiles the correct form.
!TestCase{plain}
  a.w=1
  !CheckEq{a,1,"plain"}
!EndTestCase
