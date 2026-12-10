; compile-errors-data - compile errors of data and macros: Data values beyond their size, parameters
; of a macro; the data sources of compile-errors-data.test/ (asserted in the .toml).
; Correct: each compile reports its error.
!TestCase{data_ok}
  Restore dt : Read a.l,b.l
  !CheckEq{a+b,300,"data"}
  dt: Data.l 100,200
!EndTestCase
