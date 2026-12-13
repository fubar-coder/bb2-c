; doublebuffer - smooth animation with two bitmaps
;
; Shows: double buffering in Blitz mode. Two bitmaps take turns: the
; program draws the next frame on the one that is not shown, and Show
; switches to it right after VWait, so the picture never shows a frame
; half drawn. Each bitmap has its own buffer for BBlit, which puts
; the background back where the balls were. Also: a NEWTYPE
; array for the moving objects, CopyBitMap, and a shape drawn by the
; program.
; The left mouse button ends it.
; From the Shell: doublebuffer [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#balls=12

NEWTYPE .Ball
  x.q : y : dx : dy
End NEWTYPE
Dim b.Ball(#balls-1)

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

BitMap 0,320,256,3
BitMap 1,320,256,3
BLITZ
Slice 0,44,3
Show 0
RGB 0,0,0,3 : RGB 1,15,4,0 : RGB 2,15,11,0 : RGB 3,15,15,10
RGB 4,0,3,7 : RGB 5,2,6,10 : RGB 6,5,9,13 : RGB 7,15,15,15

; a small ball, 16x16, as shape 0
Use BitMap 0
Cls 0
Circlef 8,8,7,1 : Circlef 7,6,4,2 : Circlef 6,5,1,3
GetaShape 0,0,0,16,16
MidHandle 0

; the background on bitmap 0, then copied to bitmap 1
Cls 0
For y=0 To 255 Step 4
  Line 0,y,319,y,4+(y/4) MOD 3
Next
BitMapOutput 0
Colour 7,4
Locate 7,1 : Print "Double buffering in Blitz mode"
CopyBitMap 0,1

; the balls start in a row with different speeds
For i=0 To #balls-1
  b(i)\x=20+i*24,40+i*12,1+i/4,1.5-i/8
Next

Buffer 0,4096                        ; one BBlit buffer for each bitmap
Buffer 1,4096
db=0 : ticks=0
Repeat
  VWait
  Show db                            ; show the frame drawn last
  db=1-db                            ; and draw on the other bitmap
  Use BitMap db
  UnBuffer db                        ; remove the balls of two frames ago
  For i=0 To #balls-1
    USEPATH b(i)
    ; move; at an edge turn round and step back inside
    \x+\dx : If \x<8 OR \x>311 Then \dx=-\dx : \x+\dx
    \y+\dy : If \y<24 OR \y>247 Then \dy=-\dy : \y+\dy
    BBlit db,0,\x,\y
  Next
  ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
