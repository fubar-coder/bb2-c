; bfor - perf benchmark: the forms of the For loop itself, change compiler-for-loops (#1440)
; @checked
; (@checked: the program runs a second time as bforchk, compiled with runtime error checking)
; Every loop has an empty body; its value is the cycles per pass, the start and the end of the
; loop shared out over the passes. Nothing is subtracted but the reading of the timer (ov): the
; empty For loop of the other programs is what this one measures, so its line empty is 0.
; Names: the counter's type, then the end value and the step: c a constant, v a variable, n a
; negative step. A Byte loop has 240 passes at most: eight of them in a row.
DEFTYPE .l
Dim t(33),al(3),aw.w(3)
l=0 : w.w=0 : b.b=0 : q.q=0 : f.f=0
t0=0 : tt=0 : th=0 : tl=0 : t2=0 : ov=0 : e=0 : s=0 : k=0 : cnt=0 : w2=2000
Statement loclcc{}
For l=1 To 2000
Next
End Statement
Statement loclvv{e,s}
For l=1 To e Step s
Next
End Statement
Statement locwcc{}
For w.w=1 To 2000
Next
End Statement
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 2
Gosub tod : t0=tt
Gosub tod : ov=tt-t0
Gosub tod : t0=tt
For l=1 To 2000
Next
Gosub tod : t(1)=tt-t0-ov
Gosub tod : t0=tt
For l=1 To 4000 Step 2
Next
Gosub tod : t(2)=tt-t0-ov
Gosub tod : t0=tt
For l=2000 To 1 Step -1
Next
Gosub tod : t(3)=tt-t0-ov
e=2000
Gosub tod : t0=tt
For l=1 To e
Next
Gosub tod : t(4)=tt-t0-ov
s=1
Gosub tod : t0=tt
For l=1 To 2000 Step s
Next
Gosub tod : t(5)=tt-t0-ov
e=2000 : s=1
Gosub tod : t0=tt
For l=1 To e Step s
Next
Gosub tod : t(6)=tt-t0-ov
e=1
Gosub tod : t0=tt
For l=2000 To e Step -1
Next
Gosub tod : t(7)=tt-t0-ov
s=-1
Gosub tod : t0=tt
For l=2000 To 1 Step s
Next
Gosub tod : t(8)=tt-t0-ov
Gosub tod : t0=tt
For w=1 To 2000
Next
Gosub tod : t(9)=tt-t0-ov
Gosub tod : t0=tt
For w=2000 To 1 Step -1
Next
Gosub tod : t(10)=tt-t0-ov
e=2000
Gosub tod : t0=tt
For w=1 To e
Next
Gosub tod : t(11)=tt-t0-ov
e=2000 : s=1
Gosub tod : t0=tt
For w=1 To e Step s
Next
Gosub tod : t(12)=tt-t0-ov
Gosub tod : t0=tt
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
For b=-120 To 119
Next
Gosub tod : t(13)=tt-t0-ov
Gosub tod : t0=tt
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
For b=119 To -120 Step -1
Next
Gosub tod : t(14)=tt-t0-ov
e=119 : s=1
Gosub tod : t0=tt
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
For b=-120 To e Step s
Next
Gosub tod : t(15)=tt-t0-ov
Gosub tod : t0=tt
For q=1 To 2000
Next
Gosub tod : t(16)=tt-t0-ov
Gosub tod : t0=tt
For q=1000 To 0.5 Step -0.5
Next
Gosub tod : t(17)=tt-t0-ov
e=2000 : s=1
Gosub tod : t0=tt
For q=1 To e Step s
Next
Gosub tod : t(18)=tt-t0-ov
Gosub tod : t0=tt
For f=1 To 2000
Next
Gosub tod : t(19)=tt-t0-ov
Gosub tod : t0=tt
For f=2000 To 1 Step -1
Next
Gosub tod : t(20)=tt-t0-ov
e=2000 : s=1
Gosub tod : t0=tt
For f=1 To e Step s
Next
Gosub tod : t(21)=tt-t0-ov
k=2
Gosub tod : t0=tt
For al(k)=1 To 2000
Next
Gosub tod : t(22)=tt-t0-ov
e=2000 : s=1
Gosub tod : t0=tt
For al(k)=1 To e Step s
Next
Gosub tod : t(23)=tt-t0-ov
Gosub tod : t0=tt
For aw(k)=1 To 2000
Next
Gosub tod : t(24)=tt-t0-ov
Gosub tod : t0=tt
loclcc{}
Gosub tod : t(25)=tt-t0-ov
Gosub tod : t0=tt
loclvv{2000,1}
Gosub tod : t(26)=tt-t0-ov
Gosub tod : t0=tt
locwcc{}
Gosub tod : t(27)=tt-t0-ov
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
Wend
Gosub tod : t(28)=tt-t0-ov
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
For l=2 To 1
Next
Wend
Gosub tod : t(29)=tt-t0-ov
e=1 : s=1
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
For l=2 To e Step s
Next
Wend
Gosub tod : t(30)=tt-t0-ov
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
For l=1 To 1
Next
Wend
Gosub tod : t(31)=tt-t0-ov
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
For l=1 To 2
Pop For
Goto popcc_out
Next
popcc_out:
Wend
Gosub tod : t(32)=tt-t0-ov
e=2 : s=1
Gosub tod : t0=tt
cnt=0
While cnt<w2
cnt+1
For l=1 To e Step s
Pop For
Goto popvv_out
Next
popvv_out:
Wend
Gosub tod : t(33)=tt-t0-ov
AMIGA
NPrint "empty 0 2000 1"
NPrint "longcc ",t(1)," 2000 1"
NPrint "longcc2 ",t(2)," 2000 1"
NPrint "longcn ",t(3)," 2000 1"
NPrint "longvc ",t(4)," 2000 1"
NPrint "longcv ",t(5)," 2000 1"
NPrint "longvv ",t(6)," 2000 1"
NPrint "longvn ",t(7)," 2000 1"
NPrint "longcvn ",t(8)," 2000 1"
NPrint "wordcc ",t(9)," 2000 1"
NPrint "wordcn ",t(10)," 2000 1"
NPrint "wordvc ",t(11)," 2000 1"
NPrint "wordvv ",t(12)," 2000 1"
NPrint "bytecc ",t(13)," 1920 1"
NPrint "bytecn ",t(14)," 1920 1"
NPrint "bytevv ",t(15)," 1920 1"
NPrint "quickcc ",t(16)," 2000 1"
NPrint "quickcn ",t(17)," 2000 1"
NPrint "quickvv ",t(18)," 2000 1"
NPrint "floatcc ",t(19)," 2000 1"
NPrint "floatcn ",t(20)," 2000 1"
NPrint "floatvv ",t(21)," 2000 1"
NPrint "arrcc ",t(22)," 2000 1"
NPrint "arrvv ",t(23)," 2000 1"
NPrint "arrwcc ",t(24)," 2000 1"
NPrint "locallcc ",t(25)," 2000 1"
NPrint "locallvv ",t(26)," 2000 1"
NPrint "localwcc ",t(27)," 2000 1"
NPrint "while ",t(28)," 2000 1"
NPrint "nopasscc ",t(29)," 2000 1"
NPrint "nopassvv ",t(30)," 2000 1"
NPrint "onecc ",t(31)," 2000 1"
NPrint "popcc ",t(32)," 2000 1"
NPrint "popvv ",t(33)," 2000 1"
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
