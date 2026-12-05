; btrk - perf benchmark: the module players of the RWE userlibs ciatrklib
; (PlayTracker) and ritrackerlib (TrackPlay): ciatrklib's CIA interrupt per
; frame, as bmod's vblmod (the loop lp, the same code, runs while the
; interrupt plays the module; the module starts right after a VWait), and one
; tick of the play routine per call, as bmod's playmed: the program calls
; PlayTracker (ciatrklib without its CIA interrupt, ChangeTrackerVBlank,
; whose timers would be the benchmark's) and TrackPlay itself, the module of
; bmod (t111_song.mod: speed 6, a row every sixth call), 2000 calls per loop.
; The value per call (the mean over the ticks).  The module is read by the
; program and given to DecodeModule and TrackInit: the original's
; LoadTrackerModule calls OpenFromLock (dos.library V36), a crash on the
; A500's Kickstart 1.3 (#1146).
; The OS's vertical-blank handling after BLITZ runs a start-up transient
; (every frame costs 70 to 300 cycles more for the first 25 to 110 frames,
; #1257), as in bmod: the program waits 300 frames after the timer set-up,
; measures the baseline `empty` last (printed first) and has the guard line
; `settle` (a loop right after the wait: 0 while the transient is over).
; The original's ciatrklib ends at its start on the A500's 68000: its init
; (SetCIAInt, 'TryTimerA) reads a long at the odd address 1, an address
; error (#450).  Its orig pass therefore runs the reference with exactly that
; fix, MOVEQ #0,D0 and two NOPs for the 6 bytes of the read at offset 0xc8a
; of ciatrklib.obj (the play routine untouched): the target of playtracker
; and of ciaint.
; @orig-patch ciatrklib 0xc8a 203900000001 70004e714e71 (#450)
; @rwe ciatrklib ritrackerlib
DEFTYPE .l
Dim t(5)
m0=AllocMem_(4096,$10002)
m1=AllocMem_(4096,$10002)
For k=0 To 1
  n$="CORPUS:data/t111_song.mod"
  f=Open_(&n$,1005)
  If k=0 Then r=Read_(f,m0,4096) Else r=Read_(f,m1,4096)
  Close_ f
Next
DecodeModule 0,m0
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
VWait : r=StartTracker(0)
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(5)=tt-t0
StopTracker
ChangeTrackerVBlank
r=StartTracker(0)
Gosub tod : t0=tt
For i=1 To 2000
PlayTracker
Next
Gosub tod : t(2)=tt-t0
StopTracker
VWait
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(0)=tt-t0
Gosub tod : t0=tt
Gosub lp
Gosub tod : t(1)=tt-t0
VWait 2
AMIGA
StopTracker
TrackInit m1
BLITZ
Poke.b $bfde00,0 : Poke.b $bfdf00,0
Poke.b $bfd400,$ff : Poke.b $bfd500,$ff
Poke.b $bfd600,$ff : Poke.b $bfd700,$ff
Poke.b $bfdf00,$51 : Poke.b $bfde00,$11
VWait 300
Gosub tod : t0=tt
For i=1 To 2000
TrackPlay
Next
Gosub tod : t(3)=tt-t0
TrackStop
VWait 2
AMIGA
NPrint "empty ",t(0)," 150200 1"
NPrint "emptylong ",t(1)," 150200 1"
NPrint "settle ",t(4)," 150200 frame"
NPrint "ciaint ",t(5)," 150200 frame"
NPrint "playtracker ",t(2)," 2000 1"
NPrint "trackplay ",t(3)," 2000 1"
FreeMem_ m0,4096 : FreeMem_ m1,4096
End
lp:
For i=1 To 150200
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
