; directmode-libcode - the debugger's direct mode after a compile reads
; library code (change acidlibs-on-demand, task 3.5): the program is
; compiled and run from the editor with runtime error checking; the scripted
; debugger module (tests/corpus/amiga/scriptdbug.c) types the lines of
; directmode-libcode.dbgscript.src at the program start, before the case
; runs. `c$=Chr$(66)` calls Chr$, inline code of stringfunclib (its
; `$a000` prefix and the code are copied into the line), `VWait:v=5` calls
; VWait, a routine of intlib with a Blitz mode variant (its `$a001`
; prefix; the Amiga mode routine is called). blitz2 reads those bytes from
; the program's copy of the library, not from blitz2:acidlibs, whose code
; it keeps in the file. A direct-mode line may use only the libraries the
; program uses, so the case uses Chr$ and VWait too. The original gives the
; same result.
; Correct: c$ is "B", v is 5.
!TestCase{libcode}
  d$=Chr$(67)
  VWait
  !CheckStrEq{c$,"B","chr"}
  !CheckEq{v,5,"vwait"}
  !CheckStrEq{d$,"C","case"}
!EndTestCase
