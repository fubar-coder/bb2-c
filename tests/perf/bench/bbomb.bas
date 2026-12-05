; bbomb - perf benchmark: the RWE userlib blitzbomberslibtwo, the four
; drawing routines of the space invaders game Blitz Bombers 2 (a game's
; per-frame calls): DrawStarField of a table of 64 stars on a plane of a
; 320 x 256 bitmap, DrawBullet and EraseBullet (3 rows, planes 0 to 3),
; KillInvader (four sprite images of 8 rows).  The star table and the
; sprite images are built in memory.  The value per call.
; @rwe blitzbomberslibtwo
DEFTYPE .l
Dim t(8)
BitMap 0,320,256,4
b=Addr BitMap(0)
plane=Peek.l(b+8)
stars=AllocMem_(64*6+6,$10001)
For i=0 To 63
  Poke.w stars+i*6,40+(i MOD 3)*40
  Poke.w stars+i*6+2,i MOD 8
  Poke.w stars+i*6+4,(i*149) MOD 9440
Next
Poke.w stars+64*6,-1
img=AllocMem_(8192,$10002)
spr=AllocMem_(128,$10001)
For i=0 To 7
  Poke.l spr+i*16,img
Next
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
DrawStarField stars,plane
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
DrawBullet b,101,50
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
EraseBullet b,101,50
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
KillInvader spr,5,2,112
Next
Gosub tod : t(5)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "starfield ",t(2)," 2000 1"
NPrint "drawbullet ",t(3)," 2000 1"
NPrint "erasebullet ",t(4)," 2000 1"
NPrint "killinvader ",t(5)," 2000 1"
FreeMem_ stars,64*6+6 : FreeMem_ img,8192 : FreeMem_ spr,128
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
