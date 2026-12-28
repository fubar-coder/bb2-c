; expr-string-cmpdirectmode.test/direct.bas: every string of the program is
; read in its own memory, so it does not contain the string library of the
; work area (a variable first used behind a string would bring it in:
; design 2d); three direct-mode lines.  It prints numbers only (a text is a
; string argument, which needs the work area): the first line's result, the
; first four characters of the second line's error text as a number (0: no
; error), the third line's result
DEFTYPE .l
Macro first
n=(a$="")
End Macro
Macro second
m=(a$+a$="")
End Macro
Macro third
m=(a$<"x")*2
End Macro
n=(a$=a$):n=0:m=5
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint n
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline2,0,0
dperror:
Dc.l 0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
e=Peek.l(?dperror):If e Then e=Peek.l(e)
NPrint e : NPrint m
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline3,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint m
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
