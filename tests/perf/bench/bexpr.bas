; bexpr - perf benchmark: the expressions of the single expression emitter
; (single-expression-emitter task 1.1: constants under a Quick, a Float and a Long,
; a Long times a Float, a Quick plus a Float, two-dimensional array elements,
; a negated Word, a Word plus a Long, a Long Mod 256, a Quick parameter, f=2*f1, jw*kw as an index;
; task 3.2: a whole division by a constant 2^k and a Word by a constant under a Long;
; task 5.3: a string comparison times a Quick constant, a Byte times one, under a Quick)
Dim t.l(24)
Dim a2.l(4,4)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : c.l=0
w1.w=1 : w2.w=2 : l1.l=1 : l2.l=2 : f.f=0 : f1.f=2.5 : q.q=0 : l.l=5 : x=1000.5
jw.w=2 : kw.w=2
sa$="a" : sb$="b" : bb.b=-100
ln.l=-1000 : wn.w=-1000 : w.w=0
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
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
q=0.9
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
f=0.5
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
f=-2.5
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
l=1.9
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
f=l*f1
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
f=x+f1
Next
Gosub tod : t(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=a2(w1,w2)
Next
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=a2(1,2)
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=a2(l1,l2)
Next
Gosub tod : t(10)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=a2(w1+1,w2+1)
Next
Gosub tod : t(11)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
l=-1
Next
Gosub tod : t(12)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
l=w1+l1
Next
Gosub tod : t(13)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=l MOD 256
Next
Gosub tod : t(14)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
q=QLimit(0.9,0,1)
Next
Gosub tod : t(15)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
f=2*f1
Next
Gosub tod : t(16)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=a2(1,jw*kw)
Next
Gosub tod : t(17)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=ln/16
Next
Gosub tod : t(18)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
w=wn/16
Next
Gosub tod : t(19)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=wn/16
Next
Gosub tod : t(20)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=wn/10
Next
Gosub tod : t(21)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
q=(sa$<sb$)*1.5
Next
Gosub tod : t(22)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
q=bb*1.25
Next
Gosub tod : t(23)=tt-t0
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "qconst ",t(2)," 2000 1"
NPrint "fconst ",t(3)," 2000 1"
NPrint "fnegconst ",t(4)," 2000 1"
NPrint "lconstf ",t(5)," 2000 1"
NPrint "lmulf ",t(6)," 2000 1"
NPrint "qaddf ",t(7)," 2000 1"
NPrint "idx2 ",t(8)," 2000 1"
NPrint "idx2c ",t(9)," 2000 1"
NPrint "idx2l ",t(10)," 2000 1"
NPrint "idx2e ",t(11)," 2000 1"
NPrint "wneg ",t(12)," 2000 1"
NPrint "wplusl ",t(13)," 2000 1"
NPrint "lmod256 ",t(14)," 2000 1"
NPrint "qparm ",t(15)," 2000 1"
NPrint "fmul2 ",t(16)," 2000 1"
NPrint "idx2w ",t(17)," 2000 1"
NPrint "ldiv16 ",t(18)," 2000 1"
NPrint "wdiv16 ",t(19)," 2000 1"
NPrint "wldiv16 ",t(20)," 2000 1"
NPrint "wldiv10 ",t(21)," 2000 1"
NPrint "strcmpq ",t(22)," 2000 1"
NPrint "bytemulq ",t(23)," 2000 1"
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
