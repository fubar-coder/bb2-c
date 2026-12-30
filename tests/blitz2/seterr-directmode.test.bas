; seterr-directmode (OpenSpec change seterr-scope, #1466) - SetErr in a
; line of the debugger's direct mode: its handler would outlive the line.
; The scripted debugger module (tests/corpus/amiga/scriptdbug.c) types the
; lines of seterr-directmode.dbgscript.src at the program start; the case
; prints the module's log.
; Correct: "Illegal direct mode command", the line is not run (a stays 0),
; the next line is, and the program's own handler takes its error.
DEFTYPE .l
!TestCase{refused}
  SetErr
    n=n+1
    Goto sd_on
  End SetErr
  MOVE.l #0,d0:TRAP #0
.sd_on
  ClrErr
  !CheckEq{a,0,"a"}
  !CheckEq{b,6,"b"}
  !CheckEq{n,1,"handler"}
  Dim lg.b(4100)                      ; the module's log
  l=0
  If ReadFile(0,"CORPUS:scriptdbug.log")
    l=Lof(0)
    If l>4096 Then l=4096
    ReadMem 0,&lg(0),l
    CloseFile 0
  EndIf
  Poke.b &lg(0)+l,0
  NPrint Peek$(&lg(0))
!EndTestCase
