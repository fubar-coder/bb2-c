; directmode-api - the state of a running program is protected (change
; compiler-ui-to-ted, spec compiler/host-interface): while a compiled
; program runs, the compiler refuses the calls of its host that would change
; the program, its symbols, its buffers or the options (b2api.h B2_BUSY),
; and only then it compiles lines of direct mode.  The stub runs
; program.bas from the editor and makes the calls itself (the job line's
; "api", tests/corpus/amiga/tedstub.c): a line of direct mode before and
; after the run, the calls 1 s after the start, while the program is in
; the code of its first direct-mode line.  Then the program is compiled and run
; once more and the driver compiled again.
; Correct: no code and an error text outside the run; every call "busy" and
; nothing changed; the program goes on, its direct-mode lines behind the
; calls are compiled (w is v+7, the wrong line gives its error text), and so
; are the programs behind it.
!TestCase{driver}
  !CheckEq{1,1,"driver"}
!EndTestCase
