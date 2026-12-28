; bmisc - perf benchmark: ShapeWidth, ShapeHeight, Handle, palettes, VPos, NTSC, InFront;
; behind them Red, AGAPalRGB, CyclePalette, MixPalette, DuplicatePalette,
; DoFade, XFlip, Scale, Rotate, InFrontF, GetaSprite and QAngle
DEFTYPE .l
Dim t(26)
a=123456 : c=0
BitMap 0,320,256,3
BitMap 1,64,64,3
Use BitMap 1
Boxf 0,0,15,15,5 : Boxf 4,4,11,11,2
GetaShape 0,0,0,16,16
Boxf 0,0,31,31,3
GetaShape 1,0,0,32,32
BitMap 2,32,32,2
Use BitMap 2
Boxf 0,0,15,15,3
GetaShape 2,0,0,16,16
GetaSprite 0,2
Buffer 0,16384
Queue 0,64
Dim pts.w(8)
pts(0)=10:pts(1)=10:pts(2)=60:pts(3)=20:pts(4)=30:pts(5)=50

For i=0 To 7 : PalRGB 0,i,i,i,i : PalRGB 1,i,15,i,0 : Next
PalRGB 2,7,1,1,1
q1.q=0.5
InitPalette 3,8
For i=0 To 7 : PalRGB 3,i,i*2,15-i,i : Next
Poke.w Addr Palette(3)+6,-1 : SetCycle 3,0,1,7,1
CopyShape 0,3
q2.q=0.125 : q3.q=0
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
Slice 0,44,320,256,$fff8,3,8,8,320,320
Use BitMap 0
Show 0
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
c=ShapeWidth(0)
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=ShapeHeight(0)
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
Handle 0,0,0
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
PalRGB 0,1,15,0,0
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
ShowPalette 0
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
Use Palette 0
Next
Gosub tod : t(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
FadePalette 1,2,q1
Next
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=VPos
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=NTSC
Next
Gosub tod : t(10)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
InFront 4
Next
Gosub tod : t(11)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Red(1)
Next
Gosub tod : t(12)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
AGAPalRGB 3,1,255,128,0
Next
Gosub tod : t(13)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
CyclePalette 3
Next
Gosub tod : t(14)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
MixPalette 3,1,2,q1
Next
Gosub tod : t(15)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
DuplicatePalette 3,2
Next
Gosub tod : t(16)=tt-t0
ASyncFade On
Gosub tod : t0=tt
For i=1 To 200
FadeIn 3
DoFade : DoFade : DoFade : DoFade : DoFade : DoFade : DoFade : DoFade
DoFade : DoFade : DoFade : DoFade : DoFade : DoFade : DoFade : DoFade
Next
Gosub tod : t(17)=tt-t0
ASyncFade Off
Gosub tod : t0=tt
For i=1 To 500
XFlip 3
Next
Gosub tod : t(18)=tt-t0
Gosub tod : t0=tt
For i=1 To 4
CopyShape 0,10+i : Scale 10+i,2,2
Next
Gosub tod : t(19)=tt-t0
Gosub tod : t0=tt
For i=1 To 50
CopyShape 0,5 : Rotate 5,q2
Next
Gosub tod : t(20)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
InFrontF 4
Next
Gosub tod : t(21)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
GetaSprite 1,2
Next
Gosub tod : t(22)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
q3=QAngle(10,20,200,150)
Next
Gosub tod : t(23)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "shapewidth ",t(2)," 2000 1"
NPrint "shapeheight ",t(3)," 2000 1"
NPrint "handle ",t(4)," 2000 1"
NPrint "palrgb ",t(5)," 2000 1"
NPrint "showpalette ",t(6)," 500 1"
NPrint "usepalette ",t(7)," 500 1"
NPrint "fadepalette ",t(8)," 200 1"
NPrint "vpos ",t(9)," 2000 1"
NPrint "ntsc ",t(10)," 2000 1"
NPrint "infront ",t(11)," 2000 1"
NPrint "red ",t(12)," 2000 1"
NPrint "agapalrgb ",t(13)," 2000 1"
NPrint "cyclepalette ",t(14)," 2000 1"
NPrint "mixpalette ",t(15)," 500 1"
NPrint "duplicatepalette ",t(16)," 500 1"
NPrint "dofade ",t(17)," 200 16"
NPrint "xflip ",t(18)," 500 1"
NPrint "scale ",t(19)," 4 1"
NPrint "rotate ",t(20)," 50 1"
NPrint "infrontf ",t(21)," 2000 1"
NPrint "getasprite ",t(22)," 500 1"
NPrint "qangle ",t(23)," 2000 1"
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

