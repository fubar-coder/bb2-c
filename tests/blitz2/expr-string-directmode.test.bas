; expr-string-directmode - direct-mode lines in a program whose strings are
; all assigned from their own memory (change string-direct-paths): it does
; not contain the string library of the work area, and a direct-mode line
; has only the libraries of the program.  direct.bas runs from the editor
; and gives four lines to direct mode: a literal, a variable, three strings
; joined (which needs the work area) and a variable again.
; Correct: the lines of one string run; the third gives "Library not
; Available in Direct Mode" (1281974898 is its "Libr"), changes nothing, and
; the program and the fourth line go on.
!TestCase{driver}
  !CheckEq{1,1,"driver"}
!EndTestCase
