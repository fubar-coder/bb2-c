; directmode-stack (#1268, a bug of the port) - a direct-mode line (the
; debugger's EXECUTE) was compiled on the stack of the debugged program,
; 4000 bytes here (`stack = 4000`, a default shell's), while the port's
; evaluator needs several hundred bytes per nesting level: four nested
; calls, eight parentheses or a sum of 16 constants overran it and took
; the machine down.  The scripted debugger module types the lines of
; directmode-stack.dbgscript.src at the program start: b=-5, then
; a=Abs(Abs(Abs(Abs(b)))), c=((((((((b+1)))))))), d = a sum of 16 ones,
; h = 25 nested Abs around b (the longest line of 128 characters), e = 30
; nested Abs around b (written with the macros below), g = 7 times -(
; around 30 Abs around a sum of 64 ones (the 270 bytes of the longest line
; debuglib takes), then f=7.  The case prints the module's log.  g's line
; ended with "Expression too Complex" until single-expression-emitter
; task 5.2 (the typing pass's walks take less stack per level); it is
; compiled now, as the original 1.95 compiles it (the user's decision of
; 2026-12-07).
; Correct: every line is compiled and run (a=5, c=-4, d=16, h=5, e=5,
; g=-64, f=7), no "Expression too Complex", and the session goes on.
DEFTYPE .l
Macro nest10
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
Macro shut10
))))))))))
End Macro
Macro ones16
1+1+1+1+1+1+1+1+1+1+1+1+1+1+1+1
End Macro
Macro ones64
!ones16+!ones16+!ones16+!ones16
End Macro

!TestCase{lines}
  a=a : b=b : c=c : d=d : e=Abs(e) : f=f : g=g : h=h
  !CheckEq{a,5,"abs4"}
  !CheckEq{c,-4,"brackets8"}
  !CheckEq{d,16,"sum16"}
  !CheckEq{h,5,"abs25"}
  !CheckEq{e,5,"abs30"}
  !CheckEq{g,-64,"deep"}
  !CheckEq{f,7,"after"}
  ; the module's log
  Dim lg.b(4100)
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
