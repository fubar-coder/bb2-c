; scrolling - smooth scrolling over a bitmap larger than the display
;
; Shows: a bitmap of 640x512 pixels, four times the display, and the long
; form of Slice that can show a part of a wider bitmap; Show with a
; position moves the visible part pixel by pixel, once a frame after
; VWait. The view glides along a path by itself; a joystick in port 2
; moves it by hand.
; The left mouse button ends it.
; From the Shell: scrolling [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#w=640 : #h=512                      ; the bitmap
#vw=320 : #vh=256                    ; the display

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

; the path of the view: 256 points on a figure of eight, computed once
Dim px.w(255),py.w(255)
For i=0 To 255
  a.f=i : a=a*3.14159/128            ; the angle in radians, a Float
  px(i)=(#w-#vw)/2+(#w-#vw)/2*Cos(a)
  py(i)=(#h-#vh)/2+(#h-#vh)/2*Sin(a*2)
Next

BitMap 0,#w,#h,3
BLITZ
; the long form: width, height, flags (low resolution, $FFF8), bitplanes,
; sprites, colours, and the widths of the bitmaps it shows
Slice 0,44,#vw,#vh,$FFF8,3,8,8,#w,#w
RGB 0,0,0,0 : RGB 1,15,15,15 : RGB 2,15,0,0 : RGB 3,0,12,0
RGB 4,0,0,15 : RGB 5,15,15,0 : RGB 6,0,15,15 : RGB 7,6,6,6

; draw the big picture: a grid of numbered squares
Cls 0
BitMapOutput 0
For y=0 To #h-1 Step 64
  For x=0 To #w-1 Step 64
    c=2+((x+y)/64) MOD 5
    Boxf x+2,y+2,x+61,y+61,c
    Box x,y,x+63,y+63,7
    Circlef x+32,y+32,16,1
    Colour 0,1
    Locate x/8+3,y/8+3 : Print Right$("0"+Str$(x/64+y/64*10),2)
  Next
Next
Box 0,0,#w-1,#h-1,1

i=0 : ticks=0 : manual=False
x=px(0) : y=py(0)
Repeat
  VWait
  Show 0,x,y                         ; the part of the bitmap from x,y
  If Joyx(1)<>0 OR Joyy(1)<>0 Then manual=True
  If manual                          ; by hand, 2 pixels a frame
    x=QLimit(x+Joyx(1)*2,0,#w-#vw)
    y=QLimit(y+Joyy(1)*2,0,#h-#vh)
  Else                               ; along the path
    i=(i+1) AND 255
    x=px(i) : y=py(i)
  EndIf
  ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
