; expr-string-directmode.test/direct.bas: every string of the program is
; assigned from its own memory, so it does not contain the string library
; of the work area; four direct-mode lines.  It prints numbers only (a text
; is a string argument, which needs the work area): how many lines ran, the
; lengths of b$ and c$, the first four characters of the third line's error
; text as a number (0: no error), how many lines ran, the length of c$
DEFTYPE .l
Macro first
b$="lit"
End Macro
Macro second
c$=b$:n=n+1
End Macro
Macro third
c$=b$+c$+b$
End Macro
Macro fourth
c$=a$:n=n+1
End Macro
a$="program":b$=a$:c$=b$:n=0
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline1,0,0,0
Dc.w 0
TRAP #15
Dc.l dpline2,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
NPrint n : NPrint Len(b$) : NPrint Len(c$)
MOVEM.l d0-d7/a0-a6,-(a7)
TRAP #15
Dc.l dpline3,0,0
dperror:
Dc.l 0
Dc.w 0
TRAP #15
Dc.l dpline4,0,0,0
Dc.w 0
MOVEM.l (a7)+,d0-d7/a0-a6
e=Peek.l(?dperror):If e Then e=Peek.l(e)
NPrint e : NPrint n : NPrint Len(c$)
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
dpline4:
Dc.b "!fourth",0
Even
