; colorcycle - palette cycling, the classic demo effect
;
; Shows: a picture of 32 colours (5 bitplanes) drawn once, and movement
; without drawing anything: every frame the colours move one step through
; the colour registers with RGB, so the rings seem to flow outwards and
; the bars to scroll. The colours come from a table of 30 shades,
; computed with whole numbers.
; The left mouse button ends it.
; From the Shell: colorcycle [SECONDS] ends by itself after SECONDS.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#n=30                                ; colours 1 to 30 cycle
endafter=0 : If NumPars>0 Then endafter=Val(Par$(1))

; a rainbow of #n shades: red, green and blue (0-15) rise and fall in
; turn, each shade a third further round the circle
Dim r.w(#n-1),g.w(#n-1),b.w(#n-1)
For i.w=0 To #n-1
  r(i)=QLimit(15-QAbs(i)*3/2,0,15)+QLimit(15-QAbs(i-#n)*3/2,0,15)
  g(i)=QLimit(15-QAbs(i-10)*3/2,0,15)
  b(i)=QLimit(15-QAbs(i-20)*3/2,0,15)
Next

BitMap 0,320,256,5
BLITZ
Slice 0,44,5
Show 0
RGB 0,0,0,0 : RGB 31,15,15,15

; rings: filled circles from the largest to the smallest, one colour
; each; then bars along the bottom
Cls 0
c=0
For rad=180 To 4 Step -4
  Circlef 160,110,rad,rad*3/4,1+c
  c=(c+1) MOD #n
Next
For x=0 To 319 Step 4
  Boxf x,224,x+3,255,1+(x/4) MOD #n
Next
BitMapOutput 0
Colour 31,0
Locate 13,27 : Print "Palette cycling"

t=0 : ticks=0
Repeat
  VWait
  For k.w=0 To #n-1                  ; colour 1+k gets shade k+t
    s=(k+t) MOD #n
    RGB 1+k,r(s),g(s),b(s)
  Next
  t=(t+1) MOD #n
  ticks+1
Until Joyb(0)=1 OR (endafter>0 AND ticks>=endafter*50)
End
