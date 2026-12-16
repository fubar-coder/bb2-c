; directmode-panic.test/compiling.bas: the direct-mode line !endless never
; ends to expand, the program is removed while the compiler works on it
Macro endless
!endless
End Macro
NPrint "compiling"
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint "went on"
End
dpline:
Dc.b "!endless",0
Even
