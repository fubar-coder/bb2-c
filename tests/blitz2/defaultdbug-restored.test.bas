; defaultdbug-restored - a compile that needs blitz2:defaultdbug and does
; not find it gives no message (as the start did before) and loads nothing;
; the next such compile, after the file is back, loads it (change
; acidlibs-on-demand, design D11). After the driver's executable (job
; j000) the cell renames the module away (cli=away), runs the driver from
; the editor with runtime error checking (run=gone: no module, no
; message, the program runs without the debugger), renames it back
; (cli=back) and runs it again (r001): the scripted module types v=5
; (defaultdbug.dbgscript.src) at the program start.
; Correct: in the run r001 v is 5.
!TestCase{restored}
  !CheckEq{v,5,"v"}
!EndTestCase
