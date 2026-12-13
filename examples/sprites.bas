; sprites - hardware sprites, mouse or joystick, and collisions
;
; Shows: shapes drawn by the program turned into sprites (GetaSprite),
; ShowSprite on the sprite channels of a slice and their colours, moving
; a sprite with the mouse (Mouse On, MouseX, MouseY) or a joystick in
; port 2 (Joyx, Joyy), the hardware collisions of a sprite with a colour
; of the bitmap (SetColl, DoColl, PColl), and the collision of two
; sprites (SpritesHit).
; Move the ship with the mouse or a joystick; the walls flash the screen,
; the balls count as hits. The left mouse button ends it.
; From the Shell: sprites [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#balls=3
endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))
Dim bx(#balls-1),by(#balls-1),bdx(#balls-1),bdy(#balls-1)

; draw the two sprite images on a small bitmap of 2 bitplanes (sprites
; have 3 colours and a see-through colour 0)
BitMap 1,32,16,2
BitMap 0,320,256,3
BLITZ
Use BitMap 1
Cls 0
Line 8,0,15,15,1 : Line 8,0,0,15,1 : Line 0,15,15,15,1   ; a ship
Line 8,4,4,13,2 : Line 8,4,12,13,2 : Line 4,13,12,13,2
Plot 8,9,3
GetaShape 0,0,0,16,16
Circlef 24,8,7,1 : Circlef 23,6,3,2 : Plot 22,5,3        ; a ball
GetaShape 1,16,0,16,16
MidHandle 0 : MidHandle 1
GetaSprite 0,0                       ; sprite 0: the ship
GetaSprite 1,1                       ; sprite 1: the ball

Slice 0,44,3
Show 0
Use BitMap 0
RGB 0,0,0,2 : RGB 1,12,12,12 : RGB 2,6,6,12 : RGB 3,15,8,0
RGB 17,0,15,0 : RGB 18,0,8,0 : RGB 19,15,15,15     ; channels 0 and 1
RGB 21,15,0,0 : RGB 22,8,0,0 : RGB 23,15,15,0      ; channels 2 and 3
RGB 25,15,0,0 : RGB 26,8,0,0 : RGB 27,15,15,0      ; channels 4 and 5
RGB 29,15,0,0 : RGB 30,8,0,0 : RGB 31,15,15,0      ; channels 6 and 7

; the playfield: walls in colour 3, the only colour that collides
Cls 0
Box 0,0,319,255,3
Boxf 60,60,100,70,3 : Boxf 220,60,260,70,3
Boxf 140,150,180,200,3
For i=0 To 40 : Plot (i*97) MOD 320,(i*53) MOD 256,1 : Next
BitMapOutput 0
Colour 2,0
SetColl 3,3                          ; colour 3 of 3 bitplanes collides

; the balls start in different places
For i=0 To #balls-1
  bx(i)=40+i*100 : by(i)=200-i*60 : bdx(i)=1+i*0.5 : bdy(i)=1.5-i*0.5
  If bdy(i)=0 Then bdy(i)=1
Next

Mouse On
MouseArea 8,8,311,247                ; the ship stays on the screen
PositionMouse 160,120
x=160 : y=120 : hits=0 : flash=0 : ticks=0
Repeat
  VWait
  ; the mouse, or the joystick when it is pushed
  If Joyx(1)<>0 OR Joyy(1)<>0
    x=QLimit(x+Joyx(1)*2,8,311) : y=QLimit(y+Joyy(1)*2,8,247)
    PositionMouse x,y
  Else
    x=MouseX : y=MouseY
  EndIf
  ShowSprite 0,x,y,0                 ; the ship on channel 0
  For i=0 To #balls-1
    bx(i)+bdx(i) : If bx(i)<8 OR bx(i)>311 Then bdx(i)=-bdx(i) : bx(i)+bdx(i)
    by(i)+bdy(i) : If by(i)<8 OR by(i)>247 Then bdy(i)=-bdy(i) : by(i)+bdy(i)
    ShowSprite 1,bx(i),by(i),2+i*2   ; the balls on channels 2, 4 and 6
    If SpritesHit(0,x,y,1,bx(i),by(i))
      hits+1 : bdx(i)=-bdx(i) : bdy(i)=-bdy(i)
    EndIf
  Next
  DoColl                             ; what the hardware saw last frame
  If PColl(0) Then flash=4           ; the ship touched a wall
  If flash>0 Then RGB 0,flash*3,0,2 : flash-1 Else RGB 0,0,0,2
  Locate 1,1 : Print "Hits: ",hits,"  "
  ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
