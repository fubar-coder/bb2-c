; display - a Blitz mode display: slice, bitmap, palette and drawing
;
; Shows: BitMap, BLITZ, Slice and Show (the display of Blitz mode), RGB
; for the palette, ColSplit to change a colour further down the display
; (a sky made of 16 shades with one colour register), and drawing on the
; bitmap: Cls, Plot, Line, Box, Boxf, Circle, Circlef (also as an
; ellipse), Polyf, and text
; with BitMapOutput, Locate and Print.
; The left mouse button ends it.
; From the Shell: display [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

; the polygon for Polyf: pairs of x,y as Words
Dim house.w(9)
For i=0 To 9 : Read house(i) : Next
Data.w 200,200, 200,175, 220,160, 240,175, 240,200

BitMap 0,320,256,3                   ; 320x256 pixels, 3 bitplanes: 8 colours
BLITZ                                ; Blitz mode: the program owns the display
Slice 0,44,3                         ; a 3 bitplane slice from line 44
Show 0                               ; bitmap 0 in it

; the palette: register, red, green, blue (0-15 each)
RGB 0,0,0,4      ; sky (changed further down by ColSplit)
RGB 1,15,15,15   ; white
RGB 2,15,13,0    ; sun yellow
RGB 3,2,9,2      ; green hills
RGB 4,1,5,1      ; dark green
RGB 5,10,4,2     ; house red
RGB 6,0,0,0      ; black
RGB 7,8,8,8      ; grey

; a sky that gets lighter towards the horizon: colour 0 changes every
; 12 lines; the copper does this while the picture is drawn
For k.w=0 To 15                      ; .w: whole numbers, k/2 is whole too
  ColSplit 0,k/2,k/2,4+k*3/4,k*12
Next

Cls 0
For a=0 To 15                        ; its rays, 16 around the circle
  w.f=a : w=w*3.14159/8              ; the angle in radians, a Float
  Line 250,60,250+40*Cos(w),60+40*Sin(w),2
Next
Circlef 250,60,24,2                  ; the sun again, over the rays
Circlef 70,200,110,50,3              ; hills: ellipses, half hidden
Circlef 260,200,90,70,3              ; by the ground
Circlef 170,205,60,30,4
Boxf 0,200,319,255,4                 ; the ground
Polyf 5,&house(0),5                  ; a house
Boxf 214,186,224,200,6               ; its door
Box 228,180,236,188,1                ; a window
For i=0 To 30                        ; stars
  Plot (i*73) MOD 320,(i*37) MOD 90,1
Next
Circle 60,50,14,1                    ; a moon outline

BitMapOutput 0
Colour 1,4
Locate 2,28 : Print "Blitz mode: slice, bitmap and palette"
Locate 2,30 : Print "Click the left mouse button to end"

ticks=0
Repeat
  VWait : ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
