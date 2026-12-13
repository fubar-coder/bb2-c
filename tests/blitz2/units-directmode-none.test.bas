; units-directmode-none - a direct-mode line needs compilerlib, which the
; program does not use (change compilerlib-routine-linking, task 4.3):
; the program calls no compilerlib routine; the scripted debugger module
; types the lines of units-directmode-none.dbgscript.src at the program
; start, a Long times a Quick with a fraction (mixmult) and a Long divided
; by it (lqdiv).  A direct-mode line may use only the libraries the
; program uses, as before.  The case prints the module's log.
; Correct: both lines give "Library not Available in Direct Mode", n and m
; stay 0.
!TestCase{product}
  x.q=x : k.l=k : n.l=n : m.l=m
  !CheckEq{n,0,"mixmult"}
  !CheckEq{m,0,"lqdiv"}
  ; the module's log
  Dim lg.b(4100)
  l.l=0
  If ReadFile(0,"CORPUS:scriptdbug.log")
    l=Lof(0)
    If l>4096 Then l=4096
    ReadMem 0,&lg(0),l
    CloseFile 0
  EndIf
  Poke.b &lg(0)+l,0
  NPrint Peek$(&lg(0))
!EndTestCase
