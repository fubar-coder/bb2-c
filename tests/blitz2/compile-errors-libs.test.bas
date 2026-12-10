; compile-errors-libs - compile errors of library tokens and modes: TokeJsr and SysJsr with a bad
; token, commands of the other mode, Use/Free/Maximum/Used of a library without objects; the data
; sources of compile-errors-libs.test/ (asserted in the .toml).
; Correct: each compile reports its error.
!TestCase{libs_ok}
  !CheckEq{Abs(-3),3,"abs"}
!EndTestCase
