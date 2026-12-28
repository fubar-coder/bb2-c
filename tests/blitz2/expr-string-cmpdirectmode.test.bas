; expr-string-cmpdirectmode - comparisons of strings in direct-mode lines
; (change string-direct-paths), which have only the libraries of the
; program.  direct.bas compares only strings read in their own memory and
; does not contain the string library of the work area; copied.bas compares
; two joined strings and may not contain compilerlib.  Both run from the
; editor, one behind the other, and give lines to direct mode.
; Correct: a line that compares two variables runs in both; a line with a
; joined string gives "Library not Available in Direct Mode" in direct.bas
; (1281974898 is its "Libr"), changes nothing, and the program goes on; the
; error leaves nothing behind for the string Cases of copied.bas, compiled
; next.
!TestCase{driver}
  !CheckEq{1,1,"driver"}
!EndTestCase
