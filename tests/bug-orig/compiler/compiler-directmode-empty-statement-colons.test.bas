; compiler-directmode-empty-statement-colons (#1270) - the empty statement
; between two colons of a direct-mode line takes back a debug record that
; direct mode never wrote: the original moves pc to the last record of the
; program, so the rest of the line (a=a+100) and its closing JMP are
; written over the program's end, never run, and the program's end code is
; overwritten.  The scripted debugger module types `a=a+1` and
; `a=a+10::a=a+100` at the program start.
; Correct: the empty statement compiles to nothing, the whole line runs:
; a is 111 before the case and 116 after it.
!TestCase{colons}
  a.l=a+5
  NPrint "a=",a
  !CheckEq{a,116,"a"}
!EndTestCase
