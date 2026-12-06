; the type warnings (change type-system-rework, spec compiler/warnings):
; one place of each exception but shiftwrap, of quickwrap (1 LSL 16) and
; of longwrap; the executable is the same with the warnings off
w.w=200 : q.q=20.875
x.q=w/9
NPrint q+w/2
f1.f=q/100
a.q=1 LSR 7
b.q=1 LSL 16
r.l=1e10
NPrint x
NPrint f1
NPrint a
NPrint b
End
