; compiler-run-after-loaddmod (#1433) - the compiled program holds the debug
; module itself, the BPTR of its segments, not the variable of the editor.
; After LOAD DEBUG MODULE, RUN without a new compile starts the program with
; the module of its compile, which is unloaded by then.  Here there is no
; module at the compile (blitz2:defaultdbug is missing), so that nothing
; freed is started: the job lines compile and run helper.bas with runtime
; error checking (first), load the scripted module (menu item 9) and choose
; RUN (item 1).  helper.bas writes its v to RAM:loaddmod.txt; the scripted
; module types v=5 at the program start.
; Correct: the file holds 5, the RUN had the module loaded before it; the
; original writes 0.
!TestCase{run_after_loaddmod}
  r.l=-1
  If ReadFile(0,"RAM:loaddmod.txt")
    FileInput 0
    r=Val(Edit$(20))
    CloseFile 0
  EndIf
  DefaultInput
  !CheckEq{r,5,"v"}
!EndTestCase
