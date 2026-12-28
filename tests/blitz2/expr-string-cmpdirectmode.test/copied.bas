; expr-string-cmpdirectmode.test/copied.bas: the program compares two
; joined strings, so it contains the string library of the work area and
; strcomp; two direct-mode lines that compare variables.  It prints their
; results.
DEFTYPE .l
Macro first
n=(a$="")
End Macro
Macro second
m=(a$<"x")*2
End Macro
n=(a$+b$=b$+a$):n=0:m=5
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline2,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint n : NPrint m
End
dpline1:
Dc.b "!first",0
Even
dpline2:
Dc.b "!second",0
Even
