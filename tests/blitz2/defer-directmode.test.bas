; defer-directmode (OpenSpec change scope-cleanup, #1477) - Defer in a line of
; the debugger's direct mode: its statement would lie in the line's code.
; The scripted debugger module (tests/corpus/amiga/scriptdbug.c) types the
; lines of defer-directmode.dbgscript.src at the program start; the case
; prints the module's log.
; Correct: "Illegal direct mode command", the line is not run (a stays 0),
; the next line is.
DEFTYPE .l
!TestCase{refused}
  !CheckEq{a,0,"a"}
  !CheckEq{b,6,"b"}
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
