; bfns - perf benchmark: FNSPrint and FNSLength of the RWE userlib
; rifnslib (the per-frame path of a game that prints a score or a
; message; 200 calls per loop, 41 million cycles).
; The built-in font (slot 0, 16 pixels wide, 8 rows), a text
; of 32 characters, into a 320 x 256 x 3 bitmap with the whole bitmap as
; the clip zone; the value is the cycles per call (32 characters).
; Behind them FNSShadowPrint of the same text, FNSWidth, and FNSPrint under
; FNSClip 48,103,256,106 (the text crosses both x edges; the rows 103 to 105
; of its 8 are inside, 103 to 106 in the original: #1128).
; rifnslib calls RIAmosFuncLib (FNSLoad, FNSUnload).
; @rwe rifnslib riamosfunclib
DEFTYPE .l
Dim t(7)
c=0
t$="Score 0123456789 Lives 3 Level 7"
BitMap 0,320,256,3
FNSOutput 0,On
FNSInk 5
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
For i=1 To 200
FNSPrint 0,8,100,t$
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=FNSLength(0,t$)
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
FNSShadowPrint 0,8,100,t$
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=FNSWidth(0)
Next
Gosub tod : t(5)=tt-t0
FNSClip 48,103,256,106
Gosub tod : t0=tt
For i=1 To 200
FNSPrint 0,8,100,t$
Next
Gosub tod : t(6)=tt-t0
FNSClipOutput
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "fnsprint ",t(2)," 200 1"
NPrint "fnslength ",t(3)," 2000 1"
NPrint "shadowprint ",t(4)," 200 1"
NPrint "fnswidth ",t(5)," 2000 1"
NPrint "fnsclipped ",t(6)," 200 1"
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
