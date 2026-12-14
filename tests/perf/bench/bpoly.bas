; bpoly - perf benchmark: polylib, the polygon fill of a 3D game's frame.
; BitMapPoly of a triangle and of a quadrangle (clockwise, inside the
; bitmap) on a 320 x 256 x 3 bitmap, RenderPoly of the triangle after
; RenderToBitmap, and ChunkyPoly of a triangle in a 64 x 48 copper chunky
; area (CustomChunky of a CopList that is not shown: the copper moves are
; written in memory).  The value per call.
DEFTYPE .l
Dim t(8)
BitMap 0,320,256,3
Dim tr.w(5),qd.w(7),ct.w(5)
tr(0)=160 : tr(1)=20 : tr(2)=300 : tr(3)=230 : tr(4)=20 : tr(5)=230
qd(0)=40 : qd(1)=40 : qd(2)=280 : qd(3)=60 : qd(4)=260 : qd(5)=220 : qd(6)=60 : qd(7)=200
ct(0)=32 : ct(1)=2 : ct(2)=62 : ct(3)=45 : ct(4)=2 : ct(5)=45
InitCopList 1,44,200,$10001,0,0,3314
CustomChunky 1,0,10,64,48,2
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
Use BitMap 0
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
For i=1 To 200
BitMapPoly 3,&tr(0),5
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
BitMapPoly 4,&qd(0),3
Next
Gosub tod : t(3)=tt-t0
RenderToBitmap 0
Gosub tod : t0=tt
For i=1 To 200
RenderPoly 3,&tr(0),6
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
ChunkyPoly 3,&ct(0),7
Next
Gosub tod : t(5)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "bitmappoly3 ",t(2)," 200 1"
NPrint "bitmappoly4 ",t(3)," 200 1"
NPrint "renderpoly ",t(4)," 200 1"
NPrint "chunkypoly ",t(5)," 500 1"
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
