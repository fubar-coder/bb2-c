; blits - shapes drawn by the program and three ways of moving them
;
; Shows: drawing a ball on a bitmap and making it a shape with
; GetaShape and MidHandle, and the three kinds of blit in Blitz mode:
; Blit draws a shape for good, QBlit (with Queue and UnQueue) draws it so
; that it can be removed again, leaving colour 0, and BBlit (with Buffer
; and UnBuffer) saves the background below it and puts it back.
; The left mouse button ends it.
; From the Shell: blits [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

BitMap 0,320,256,3
BLITZ                                ; Blitz mode
Slice 0,44,3
Show 0
RGB 0,0,0,0 : RGB 1,0,0,12 : RGB 2,5,7,15 : RGB 3,15,15,15
RGB 4,4,4,4 : RGB 5,15,6,0 : RGB 6,0,10,0 : RGB 7,10,10,10

; draw a ball and grab it as shape 0, 32x32 pixels
Cls 0
Circlef 16,16,15,1
Circlef 13,12,9,2
Circlef 11,9,4,3
GetaShape 0,0,0,32,32
MidHandle 0                          ; its handle in the middle

; the background: a grid and three labels
Cls 0
For x=0 To 319 Step 16 : Line x,20,x,255,4 : Next
For y=20 To 255 Step 16 : Line 0,y,319,y,4 : Next
BitMapOutput 0
Colour 7,0
Locate 1,0 : Print "Blit: stays"
Locate 14,0 : Print "QBlit: clears"
Locate 28,0 : Print "BBlit: keeps"

Queue 0,4                            ; room for 4 shapes in queue 0
Buffer 0,4096                        ; 4096 bytes of background in buffer 0

; three balls, each moving in its own column
x1=50 : y1=40 : dy1=1.5
x2=160 : y2=80 : dy2=2
x3=270 : y3=120 : dy3=2.5
ticks=0
Repeat
  VWait
  UnQueue 0                          ; remove the QBlit of the last frame
  UnBuffer 0                         ; put back what BBlit covered
  y1+dy1 : If y1<40 OR y1>235 Then dy1=-dy1
  y2+dy2 : If y2<40 OR y2>235 Then dy2=-dy2
  y3+dy3 : If y3<40 OR y3>235 Then dy3=-dy3
  If ticks MOD 8=0 Then Blit 0,x1,y1    ; Blit leaves a trail
  QBlit 0,0,x2,y2                    ; the grid gets holes
  BBlit 0,0,x3,y3                    ; the grid stays as it was
  ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
