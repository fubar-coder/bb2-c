; compile-errors-types - compile errors of variables and types: Exchange, arrays, Lists, the
; backslash, assignment to NewTypes, commas in a Let, NewType fields; the data sources of compile-
; errors-types.test/ (asserted in the .toml). The case compiles the correct forms.
; Correct: each compile reports its error.
!TestCase{types_ok}
  a.w=1 : b.w=2 : Exchange a,b
  !CheckEq{a,2,"exchange"}
  Dim c(5)
  c(1)=7
  !CheckEq{c(1),7,"array"}
!EndTestCase
