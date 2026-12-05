; compiler-directmode-empty-statement (#1270) - a direct-mode line (the
; debugger's EXECUTE) with a statement that takes its debug record back
; (undodebug: an empty statement, a label, an assembler line ...): in
; direct mode no record was written, so the original sets pc to the last
; record of the program.  The blank line writes its closing JMP over the
; program's end, and the direct-mode buffer, which then runs, still holds
; the previous line's code: the previous line runs again.  The scripted
; debugger module types `a=a+1` and two blank lines at the program start.
; Correct: a blank line compiles to nothing and runs nothing, a is 1
; before the case and 6 after it.
!TestCase{empty_lines}
  a.l=a+5
  NPrint "a=",a
  !CheckEq{a,6,"a"}
!EndTestCase
