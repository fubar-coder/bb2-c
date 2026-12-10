; compile-errors-names - compile errors of names: labels, procedures, fields, Shared; the data sources
; of compile-errors-names.test/ (asserted in the .toml). The case compiles the correct forms.
; Correct: each compile reports its error.
DEFTYPE .l
NEWTYPE.t
  a.w
  b.w
End NEWTYPE
Statement f{}
  Shared g
  g=3
End Statement
!TestCase{names_ok}
  DEFTYPE.t v
  v\b=5
  g.l=0 : f{}
  !CheckEq{g,3,"shared"}
  !CheckEq{v\b,5,"field"}
  !CheckEq{SizeOf.t\b,2,"offset"}
!EndTestCase
