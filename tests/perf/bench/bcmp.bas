; bcmp - perf benchmark: compiled comparisons with a default-typed (Quick) variable, #1177
; (ifwlt: If w1<w2 with two Words, perf-fastpaths task 1.2)
; (ifwge to ifand: the false side, Float, string, Until and an And of two
; comparisons, perf-fastpaths task 4.4; until: one pass of the Repeat per
; iteration of the For loop, its condition true at the first test)
Dim t.l(14)
t0.l=0 : tt.l=0 : th.l=0 : tl.l=0 : t2.l=0 : i.l=0 : c.l=0
w1.w=1000 : w2.w=2000 : f1.f=1.5 : f2.f=2.5 : a$="abc" : b$="abd"
cnt.l=999 : cq.l=1000 : l.l=5 : x=1000.5 : y=1000 : n=8 : w=2000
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
If cnt<x Then c=1
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If x>cnt Then c=1
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If cq=y Then c=1
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If n/2=Int(n/2) Then c=1
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If x>1 Then c=1
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If l>1 Then c=1
Next
Gosub tod : t(7)=tt-t0
cnt=0
Gosub tod : t0=tt
While cnt<w
cnt+1
Wend
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If w1<w2 Then c=1
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If w1>=w2 Then c=1
Next
Gosub tod : t(10)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If f1<f2 Then c=1
Next
Gosub tod : t(11)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If a$=b$ Then c=1
Next
Gosub tod : t(12)=tt-t0
cnt=w
Gosub tod : t0=tt
For i=1 To 2000
Repeat
cnt+1
Until cnt>=w
Next
Gosub tod : t(13)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If w1<w2 AND l>1 Then c=1
Next
Gosub tod : t(14)=tt-t0
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "ltq ",t(2)," 2000 1"
NPrint "qgtl ",t(3)," 2000 1"
NPrint "leqq ",t(4)," 2000 1"
NPrint "inteq ",t(5)," 2000 1"
NPrint "qgtconst ",t(6)," 2000 1"
NPrint "lgtconst ",t(7)," 2000 1"
NPrint "whilelq ",t(8)," 2000 1"
NPrint "ifwlt ",t(9)," 2000 1"
NPrint "ifwge ",t(10)," 2000 1"
NPrint "iffl ",t(11)," 2000 1"
NPrint "ifstr ",t(12)," 2000 1"
NPrint "until ",t(13)," 2000 1"
NPrint "ifand ",t(14)," 2000 1"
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
