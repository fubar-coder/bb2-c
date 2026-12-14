; @port-only
; bmulbb2 - perf benchmark: LMulBB2 and QMulBB2 (bb2mullib, #1036), the products of the original lmullib,
; with the inputs of bmath.lmul and bmath.qmul (an own program: the CD's libraries have no bb2mullib, so
; perf-original cannot compile it; the targets are those of the original's operator, bmath.lmul and
; bmath.qmul)
DEFTYPE .l
Dim t(3)
a=123456 : b=789 : c=0
q1.q=12.5 : q2.q=3.25 : q3.q=0
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 2
Gosub tod : t0=tt
For i=1 To 20000
Next
Gosub tod : t(0)=tt-t0
Gosub tod : t0=tt
For i=1 To 150000
Next
Gosub tod : t(1)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=LMulBB2(a,b)
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
q3=QMulBB2(q1,q2)
Next
Gosub tod : t(3)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "lmulbb2 ",t(2)," 2000 1"
NPrint "qmulbb2 ",t(3)," 2000 1"
End
tod:
th=Peek.b($bfd700)&255
th=(th LSL 8)+(Peek.b($bfd600)&255)
tl=Peek.b($bfd500)&255
tt=Peek.b($bfd400)&255
t2=Peek.b($bfd500)&255
If t2<>tl Then tt=Peek.b($bfd400)&255 : tl=t2
tl=(tl LSL 8)+tt
t2=Peek.b($bfd700)&255
t2=(t2 LSL 8)+(Peek.b($bfd600)&255)
If t2<>th OR tl<8 OR tl>65527 Then Goto tod
tt=-1-((th LSL 16)+tl)
Return
