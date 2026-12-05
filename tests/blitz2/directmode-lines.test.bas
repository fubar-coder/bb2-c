; directmode-lines - the debugger's direct mode: the scripted debugger
; module (tests/corpus/amiga/scriptdbug.c) types the lines of
; directmode-lines.dbgscript.src at the program start, before the case
; runs: `a=a+1` and `b=Abs(a-8)` (a line with a token: the build tokenises
; the script; a direct-mode line may use only the libraries the program
; uses, so the case uses Abs too).  The original gives the same result.
; Correct: each line is compiled and run once, in order: a is 1, b is 7.
!TestCase{lines}
  a.l=a
  b.l=Abs(b)
  !CheckEq{a,1,"a"}
  !CheckEq{b,7,"b"}
!EndTestCase
