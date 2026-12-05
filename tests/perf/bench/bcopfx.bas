; bcopfx - perf benchmark: the RWE userlib ricopperfxlib, the colour splits
; of a copper list (a game's per-frame calls): DoColSplit (after
; CopperReset, which starts the custom space again) and RedoColSplit of a
; split of 50 lines, and CopperMove (an instruction per call).  A CopList
; with a custom copper space of 4096 instructions, no display is shown.
; The value per call.
; @rwe ricopperfxlib
DEFTYPE .l
Dim t(8)
Dim c.l(5)
c(0)=0 : c(1)=0 : c(2)=0 : c(3)=255 : c(4)=128 : c(5)=64
InitCopList 0,44,256,3,8,32,4096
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
CopperReset 0,0
Gosub tod : t0=tt
For i=1 To 200
CopperReset 0,0 : DoColSplit &c(0),50,1
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
RedoColSplit &c(0),50,0
Next
Gosub tod : t(3)=tt-t0
CopperReset 0,0
Gosub tod : t0=tt
For i=1 To 2000
CopperMove $180,$fff
Next
Gosub tod : t(4)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "docolsplit ",t(2)," 200 1"
NPrint "redocolsplit ",t(3)," 200 1"
NPrint "coppermove ",t(4)," 2000 1"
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
