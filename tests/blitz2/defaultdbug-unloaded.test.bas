; defaultdbug-unloaded - blitz2:defaultdbug is loaded at the first compile
; that runs the program with the debugger, not at the start and not at a
; CREATE EXECUTABLE (change acidlibs-on-demand, design D11). The cell
; compiles the driver to an executable first (job j000), then renames
; blitz2:defaultdbug away (cli=away) and runs the driver from the editor
; with runtime error checking (r001). blitz2 finds no module there and,
; as the start did before for a missing module, gives no message: the
; program runs without the debugger, so the scripted module's line v=5
; (defaultdbug.dbgscript.src) is not typed.
; Correct: v is 0; no requester is open after the run.
!TestCase{unloaded}
  !CheckEq{v,0,"v"}
!EndTestCase
