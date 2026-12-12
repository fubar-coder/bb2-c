; defaultdbug-kept - blitz2:defaultdbug, once loaded by a compile that
; runs the program with the debugger, stays loaded (change
; acidlibs-on-demand, design D11). After the driver's executable (job
; j000) the cell runs the driver from the editor with runtime error
; checking (run=first: the first compile that needs the module loads it),
; renames the module away (cli=away) and runs the driver again (r001):
; the module loaded before is used, and the scripted module types v=5
; (defaultdbug.dbgscript.src) at the program start.
; Correct: in the run r001 v is 5.
!TestCase{kept}
  !CheckEq{v,5,"v"}
!EndTestCase
