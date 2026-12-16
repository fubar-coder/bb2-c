; directmode-panic.test/running.bas: the direct-mode line !waits is compiled
; and waits for a signal that does not come, the program is removed in it
DEFTYPE .l
Macro waits
v=6:s=Wait_($1000)
End Macro
NPrint "running"
v=1:s=0
If v=2 Then s=Wait_($1000)
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint "went on"
End
dpline:
Dc.b "!waits",0
Even
