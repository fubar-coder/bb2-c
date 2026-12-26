; compiler-func-noparam-stackchk (#1449) - with runtime error checking a
; program run from the editor checks the stack before every call of a
; procedure; the original leaves the check out for a Function without
; parameters, so an endless recursion through one runs below the lower end
; of the stack and crashes the machine.  The job line of the test runs
; compiler-func-noparam-stackchk.test/recurse.bas from the editor
; (COMPILE/RUN); the scripted debugger module logs every stop of it to
; CORPUS:scriptdbug.log, which the case then reads.
; Correct: the recursion stops with "Out of Stack Space".
DEFTYPE .l

!TestCase{stack}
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
  !Check{Instr(lg$,"user Out of Stack Space")>0,"out_of_stack"}
!EndTestCase
