; directmode-api.test/program.bas: three direct-mode lines; the first one
; waits 3 seconds, in which the stub makes its calls
DEFTYPE .l
Macro first
v=5:VWait 150
End Macro
Macro second
w=v+7
End Macro
Macro wrong
w=v+
End Macro
v=1:w=2
VWait
NPrint "begin"
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline2,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline3,0,0
dperror:
Dc.l 0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint "end ",v," ",w," ",Peek$(Peek.l(?dperror))
End
dpline1:
Dc.b "!first",0
Even
dpline2:
Dc.b "!second",0
Even
dpline3:
Dc.b "!wrong",0
Even
