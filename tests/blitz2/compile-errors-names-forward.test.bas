; compile-errors-names-forward - SizeOf of a field of a type that is only a forward name: the data source notdefined.bas.
; Correct: the data source's compile ends with its error; the case compiles the correct form.
!TestCase{plain}
  a.w=1
  !CheckEq{a,1,"plain"}
!EndTestCase
