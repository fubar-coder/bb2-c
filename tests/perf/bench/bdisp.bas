; bdisp - perf benchmark: DisplayBitMap, DisplaySprite, DisplayPalette (displaylib);
; behind them DisplayScroll, DisplayRainbow, DisplayRGB, CustomColors and
; DisplayControls on two CopLists that are not shown
DEFTYPE .l
Dim t(12)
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

For i=0 To 7 : PalRGB 0,i,i,i,i : Next
InitCopList 0,44,256,$3,8,8,0
InitCopList 1,44,256,$10003,8,8,-8
InitCopList 2,44,256,$3,8,8,20
InitPalette 1,256
For i=0 To 255 : PalRGB 1,i,i AND 15,(i LSR 4) AND 15,15-(i AND 15) : Next
Dim dx.q(256),dy.q(256)
For i=0 To 256 : dx(i)=(i AND 7)*0.25-1 : dy(i)=0.5-(i AND 3)*0.25 : Next
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
CreateDisplay 0
DisplayBitMap 0,0
DisplayPalette 0,0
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
DisplayBitMap 0,0
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
DisplayBitMap 0,0,8,8
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
DisplaySprite 0,0,100,100,0
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
DisplayPalette 0,0
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
DisplayScroll 1,&dx(0),&dy(0)
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
DisplayRainbow 1,1,1
Next
Gosub tod : t(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
DisplayRGB 1,1,100,15,8,1
Next
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
CustomColors 2,0,100,0,0,8
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
DisplayControls 2,$10,$20,$30
Next
Gosub tod : t(10)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "dispbitmap ",t(2)," 2000 1"
NPrint "dispbitmapxy ",t(3)," 2000 1"
NPrint "dispsprite ",t(4)," 2000 1"
NPrint "disppalette ",t(5)," 500 1"
NPrint "dispscroll ",t(6)," 200 1"
NPrint "disprainbow ",t(7)," 500 1"
NPrint "disprgb ",t(8)," 2000 1"
NPrint "customcolors ",t(9)," 2000 1"
NPrint "dispcontrols ",t(10)," 2000 1"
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

