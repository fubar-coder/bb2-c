; expr-string-cmpdirectmode.test/copied.bas: the program compares two
; joined strings, so it contains the string library of the work area and
; strcomp, and has a Case with a joined string, so it contains casestrcomp;
; two direct-mode lines that compare variables and one with a string Case.
; It prints their results.
DEFTYPE .l
Macro first
n=(a$="")
End Macro
Macro second
m=(a$<"x")*2
End Macro
Macro third
Select a$:Case b$:k=3:End Select
End Macro
Select a$:Case b$+"x":n=1:End Select
n=(a$+b$=b$+a$):n=0:m=5:k=0
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline2,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline3,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint n : NPrint m : NPrint k
End
dpline1:
Dc.b "!first",0
Even
dpline2:
Dc.b "!second",0
Even
dpline3:
Dc.b "!third",0
Even
