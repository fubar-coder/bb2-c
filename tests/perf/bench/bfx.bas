; bfx - perf benchmark: the RWE userlibs rifxlib and rigfxlib, the CPU loops
; over a whole bitmap (a game's per-frame effects).  Two 320 x 256 x 3
; bitmaps, the first with a pattern the program draws.  The zooms, ReduceX2
; and Derez fill the whole second bitmap (ZoomX2: 160 x 128 source pixels,
; ZoomX4: 80 x 64, ZoomX8: 40 x 32), the value per call.  ClearBitmap and
; FadeInBitmap with a delay of 1 (a delay of 0 is 2^32 turns, #669: the
; delay is a busy loop, not frames).  MergeBitplanes needs a bitmap object
; that has no planes of its own (bitmap 2, freed): its word 62 is set to 0
; before each call.
; rigfxlib needs riamosfunclib (its token table: SaveCMAP calls BSave).
; @rwe rifxlib rigfxlib riamosfunclib
DEFTYPE .l
Dim t(14)
BitMap 0,320,256,3
BitMap 1,320,256,3
BitMap 2,320,256,3
Free BitMap 2
Use BitMap 0
Boxf 0,0,319,255,1 : Boxf 20,20,300,230,2 : Boxf 60,40,260,200,4
Boxf 100,60,220,180,7 : Circlef 160,128,50,3 : Circlef 100,100,30,5
For i=0 To 255 Step 8 : Line 0,i,319,255-i,6 : Next
InitPalette 0,32
InitPalette 1,32
FillPalette 0,5,9,12,0,31
FillPalette 1,0,0,0,0,31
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
For i=1 To 10
ZoomX2 0,1,0,0,160,128
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 20
ZoomX4 0,1,0,0,80,64
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 20
ZoomX8 0,1,0,0,40,32
Next
Gosub tod : t(4)=tt-t0
InitZoomXY 0,1,0,0
Gosub tod : t0=tt
For i=1 To 2
ZoomXY 2,2,254
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 10
ReduceX2 0,1,0,0,320,256
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 10
Derez 0,1,0,0,4,256
Next
Gosub tod : t(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 5
ClearBitmap 1,1
Next
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 5
FadeInBitmap 0,1,1
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 50
CPUCls 1
Next
Gosub tod : t(10)=tt-t0
o=Addr BitMap(2)
Gosub tod : t0=tt
For i=1 To 2000
Poke.w o+62,0 : MergeBitplanes 0,1,2,6
Next
Gosub tod : t(11)=tt-t0
PaletteInfo 0
Gosub tod : t0=tt
For i=1 To 500
PalAdjust 1,0.5
Next
Gosub tod : t(12)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "zoomx2 ",t(2)," 10 1"
NPrint "zoomx4 ",t(3)," 20 1"
NPrint "zoomx8 ",t(4)," 20 1"
NPrint "zoomxy ",t(5)," 2 1"
NPrint "reducex2 ",t(6)," 10 1"
NPrint "derez ",t(7)," 10 1"
NPrint "clearbitmap ",t(8)," 5 1"
NPrint "fadeinbitmap ",t(9)," 5 1"
NPrint "cpucls ",t(10)," 50 1"
NPrint "mergebitplanes ",t(11)," 2000 1"
NPrint "paladjust ",t(12)," 500 1"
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
