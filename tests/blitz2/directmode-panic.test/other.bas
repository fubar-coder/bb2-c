; directmode-panic.test/other.bas: the program behind a !PANIC!, with two
; direct-mode lines of its own
DEFTYPE .l
Macro first
v=5
End Macro
Macro second
w=v+7
End Macro
v=1:w=2
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline2,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint "other ",v," ",w
End
dpline1:
Dc.b "!first",0
Even
dpline2:
Dc.b "!second",0
Even
