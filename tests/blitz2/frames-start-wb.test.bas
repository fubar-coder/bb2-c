; frames-start-wb (#1439) - started from the Workbench with runtime error
; checking, the main program's frame is behind varslib's init: the WBStartup
; message arrives (NumPars, Par$, FromCLI) and is replied at the end (wbrun
; waits for the reply, otherwise the session hangs).
; Correct: NumPars 1, Par$(1) the project, FromCLI false, the process ends.
DEFTYPE .l
WBStartup

!TestCase{wb_args}
  n=NumPars
  a$=Par$(1)
  f=FromCLI
  !CheckEq{n,1,"numpars"}
  !CheckStrEq{a$,"datei.txt","par1"}
  !CheckEq{f,0,"fromcli"}
!EndTestCase
