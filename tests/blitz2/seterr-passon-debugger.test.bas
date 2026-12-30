; seterr-passon-debugger (OpenSpec change seterr-scope, #1466) - a handler
; that reaches its End SetErr and has no other around it, in a program that
; runs with the debugger: the error reaches the debugger.  The job line of
; the test runs seterr-passon-debugger.test/child.bas from the editor; the
; scripted debugger module (tests/corpus/amiga/scriptdbug.c) logs every stop
; to CORPUS:scriptdbug.log, which the case then reads.  The handler writes
; how often it has run to RAM:seterr-passon.
; Correct: the debugger stops with the message, and the handler ran once.
; (The original goes on behind the End SetErr.)
DEFTYPE .l
!TestCase{passed_on}
  Dim lg.b(4100)
  l=0
  If ReadFile(0,"CORPUS:scriptdbug.log")
    l=Lof(0)
    If l>4096 Then l=4096
    ReadMem 0,&lg(0),l
    CloseFile 0
  EndIf
  Poke.b &lg(0)+l,0
  lg$=Peek$(&lg(0))
  n=0
  If ReadFile(0,"RAM:seterr-passon")
    FileInput 0
    n=Val(Edit$(20))
    CloseFile 0
  EndIf
  DefaultInput
  !Check{Instr(lg$,"user Boom")>0,"debugger"}
  !CheckEq{n,1,"handler"}
!EndTestCase
