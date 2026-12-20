; frames-start-cli (#1439) - with runtime error checking the start code
; builds the main program's frame behind varslib's init; the argument of the
; CLI must reach cliargslib as before.
; Correct: NumPars 1, Par$(1) is the argument, FromCLI is true, the program
; ends with return code 0.
DEFTYPE .l

!TestCase{cli_args}
  n=NumPars
  a$=Par$(1)
  f=FromCLI
  !CheckEq{n,1,"numpars"}
  !CheckStrEq{a$,"datei.txt","par1"}
  !CheckEq{f,-1,"fromcli"}
!EndTestCase
