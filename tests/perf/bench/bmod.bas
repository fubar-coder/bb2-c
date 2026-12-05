; bmod - perf benchmark: the PlayModule interrupt per frame, PlayMed per call
; (vblmod subtracts the loop lp, the same code, run before PlayModule; the
; module starts right after a VWait: the difference does not depend on where
; the libraries put the program); vblfx is vblmod for the module of bmod_fx.mod.spec
; (effects 0 to 4 and A, B, D and F), played after PlayMed.  The OS's vertical-blank
; handling after BLITZ runs a start-up transient (every frame costs 70 to 300
; cycles more for the first 25 to 110 frames, #1257), so the program waits 300
; frames after the timer set-up, measures the baseline `empty` last (after the
; final StopModule, printed first) and has the guard line `settle` (a loop right
; after the wait: 0 while the transient is over, 70 to 300 if it still runs)
DEFTYPE .l
Dim t(4)
c=0
LoadModule 0,"CORPUS:data/t111_song.mod"
LoadMedModule 0,"CORPUS:data/t112_song.med"
LoadModule 1,"CORPUS:data/bmod_fx.mod"
VWait 5
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 300
VWait
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(4)=tt-t0
VWait : PlayModule 0
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(1)=tt-t0
StopModule
StartMedModule 0
Gosub tod : t0=tt
For i=1 To 2000
PlayMed
Next
Gosub tod : t(2)=tt-t0
StopMed
VWait : PlayModule 1
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(3)=tt-t0
StopModule
VWait
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(0)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 147350 1"
NPrint "settle ",t(4)," 147350 frame"
NPrint "vblmod ",t(1)," 147350 frame"
NPrint "playmed ",t(2)," 2000 1"
NPrint "vblfx ",t(3)," 147350 frame"
End
lp:
For i=1 To 147350
Next
Return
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
