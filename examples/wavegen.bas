; wavegen - a wave generator: synthesis, loop finding, a guitar riff, 8SVX
;
; Shows: a complete Amiga-mode application with a window, gadgets and a
; menu. It makes sounds in the program: sine, square (with its duty
; cycle), saw, triangle, noise, an organ made of a fundamental and five
; harmonics with their own levels (additive synthesis), and a plucked
; string (the Karplus-Strong method) that sounds like a guitar.
; The loop finder looks for the loop that lets a sound repeat without a
; click: a whole number of periods that ends at a zero crossing going
; the same way as the start, and an even number of samples, as the
; Amiga's sound hardware counts words. For the plucked string the loop
; lies in the settled part after the attack. The window shows the length
; found and what is left of the error.
; Play loops the sound, Riff plays a short guitar riff. Pitch (the
; playback rate) and Tempo are two separate sliders. Save writes the
; sound as an IFF 8SVX file with its loop.
; Uses audiolib (InitSound, SoundData, LoopSound, SetPeriod, Volume),
; gadgets, menus, the file requester, and memory and files (AllocMem,
; Poke, WriteMem). Its sound takes at most 2 KB of chip memory.
; From the Shell: wavegen SECONDS [FILE] goes through every waveform,
; prints what the loop finder found, plays the riff for SECONDS, saves
; the guitar sound to FILE and ends (the tests use this).
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#maxsmp=2048                         ; the longest sound, in samples
#base=428                            ; the period the sounds are made for
#flags=$2+$4+$8+$1000                ; window: drag, depth, close, active

; the state of the generator
wave=0 : duty=50 : pitch=0 : bpm=120
Dim lv(6)                            ; the levels of the organ's harmonics
lv(1)=15 : lv(2)=8 : lv(3)=6 : lv(4)=0 : lv(5)=4 : lv(6)=2
Dim wname$(6)
For i=0 To 6 : Read wname$(i) : Next
Data$ "sine","square","saw","triangle","noise","organ","guitar"

; the sound and its loop: samples 0 to sstart-1 play once, then the
; samples sstart to sstart+slen-1 repeat
Dim smp.w(#maxsmp+2)
sstart=0 : slen=0 : scycle=0
sk=0 : serr.f=0 : sjump=0 : info$="" : seed.l=1
rate.f=3546895 : rate=rate/#base     ; samples per second (PAL)

; a sine table of 1024 steps, -127 to 127, computed with a Taylor
; series (so no maths library is needed)
Dim sn.w(1023)
For i=0 To 256
  x.f=i : x=x*3.14159265/512 : x2.f=x*x
  t.f=1-x2/72 : t=1-x2/42*t : t=1-x2/20*t : t=1-x2/6*t
  s.f=x*t                            ; sin(x) for x up to pi/2
  v.w=Int(s*127+0.5)
  sn(i)=v : sn(512-i)=v : sn((1024-i) AND 1023)=-v : sn(512+i)=-v
Next

; the periods of 34 semitones from an octave below the base: each a
; twelfth root of 2 shorter
Dim per.w(33)
f.f=2
For i=0 To 33
  per(i)=Int(#base*f+0.5)
  f=f*0.94387431
Next

; the riff: semitones above the pitch, -1 a rest, one per eighth note
Dim riff(15)
For i=0 To 15 : Read riff(i) : Next
Data 0,0,7,0,10,0,7,5, 0,0,7,0,12,10,7,-1
riffon=False : riffpos=0 : rifftime=0 : vol=0

; ---------------------------------------------------------- the sound

; the sample of a waveform at phase ph (0 to 1024 for one period)
Function.w waveval{w,ph}
  Shared sn(),lv(),duty,seed
  ii.w=Int(ph+0.5) AND 1023
  Select w
    Case 0                           ; sine
      Function Return sn(ii)
    Case 1                           ; square: high for duty percent
      If ii<duty*1024/100 Then Function Return 100 Else Function Return -100
    Case 2                           ; saw: from 0 up, down at half
      Function Return ((ii+512) AND 1023)/4-128
    Case 3                           ; triangle
      If ii<256 Then Function Return ii/2
      If ii<768 Then Function Return (512-ii)/2
      Function Return (ii-1024)/2
    Case 4                           ; noise: a random number generator
      seed=(seed*75+74) MOD 65537
      Function Return (seed AND 255)-128
    Case 5                           ; organ: the harmonics added up
      sum.l=0 : total.w=0
      For h=1 To 6
        sum+lv(h)*sn((ii*h) AND 1023) : total+lv(h)
      Next
      If total=0 Then Function Return 0
      Function Return sum/total
  End Select
End Function

; the best loop of a sound with a period of p samples, at most maxl long:
; k whole periods, rounded to an even number of samples; the k whose
; rounding is smallest wins. The results are Shared.
Statement findloop{p.f,maxl}
  Shared slen,sk,serr
  serr=1000
  For k=1 To 64
    x.f=k*p
    If x<=maxl
      l.l=Int(x/2+0.5)*2             ; the nearest even number
      d.f=Abs(l-x)
      If d<serr-0.0001 Then serr=d : slen=l : sk=k
    EndIf
  Next
End Statement

; makes the sound of the current waveform into smp() and finds its loop
Statement makesound{}
  Shared wave,smp(),sstart,slen,scycle,sk,serr,rate,seed,sjump,info$
  seed=1
  If wave=6                          ; guitar: Karplus-Strong
    n=Int(rate/110-0.5)              ; the delay for about 110 Hz
    For i=0 To n                     ; a burst of noise: the pluck
      seed=(seed*75+74) MOD 65537
      smp(i)=(seed AND 255)-128
    Next
    For i=1 To n                     ; softened, as plucked with a finger
      smp(i)=(smp(i)+smp(i-1))/2
    Next
    For i=n+1 To #maxsmp+1           ; each sample the average of two
      t.l=smp(i-n)+smp(i-n-1)        ; one period ago, a little softer
      smp(i)=t*511/1024
    Next
    p.f=n : p=p+0.5                  ; the average adds half a sample
    ; the loop starts at an upward zero crossing after the attack,
    ; on an even sample
    i=1024                           ; after the attack
    While i<#maxsmp AND NOT (smp(i-1)<0 AND smp(i)>=0)
      i+1
    Wend
    sstart=i AND -2
    findloop{p,#maxsmp-sstart}
  Else
    p.f=rate/220                     ; the note A, 220 Hz
    If wave=4
      slen=1024 : sk=0 : serr=0 : sstart=0    ; noise has no period
    Else
      sstart=0 : findloop{p,1024}
    EndIf
    ph.q=0 : inc.q=1024/p            ; the phase step of a sample
    For i=0 To sstart+slen+1
      smp(i)=waveval{wave,ph}
      ph+inc : If ph>=1024 Then ph-1024
    Next
  EndIf
  If sk>0 Then scycle=Int(p+0.5) Else scycle=0
  ; what is left: the jump where the loop starts again
  sjump=QAbs(smp(sstart+slen)-smp(sstart))
  If sk=0
    info$="no period: all "+Str$(slen)+" samples loop"
  Else
    c.w=Int(serr/(sk*p)*17312+0.5)   ; tenths of a cent
    info$="loop "+Str$(slen)+" = "+Str$(sk)+" periods, "
    info$=info$+Str$(c/10)+"."+Str$(c MOD 10)+" cents, jump "+Str$(sjump)
    If sstart>0 Then info$=info$+", from "+Str$(sstart)
  EndIf
End Statement

; puts smp() into sound 0, ready to play
Statement putsound{}
  Shared smp(),sstart,slen
  Sound 1,1                          ; silence while the sound changes
  InitSound 0,sstart+slen,#base,sstart
  For i=0 To sstart+slen-1
    SoundData 0,i,smp(i)
  Next
End Statement

; ------------------------------------------------------------- 8SVX

; writes the sound as an IFF 8SVX file; True if it worked
Function writesvx{f$}
  Shared smp(),sstart,slen,scycle,rate,wave,wname$()
  n$=wname$(wave)+" by wavegen"
  nl=(Len(n$)+1) AND -2              ; chunks have an even length
  body=sstart+slen
  hl=12+8+20+8+nl+8                  ; everything before the samples
  mem.l=AllocMem(hl+body,65536)
  If mem=0 Then Function Return False
  Poke.l mem,$464F524D               ; "FORM"
  Poke.l mem+4,hl-8+body
  Poke.l mem+8,$38535658             ; "8SVX"
  Poke.l mem+12,$56484452            ; "VHDR"
  Poke.l mem+16,20
  Poke.l mem+20,sstart               ; oneShotHiSamples
  Poke.l mem+24,slen                 ; repeatHiSamples
  Poke.l mem+28,scycle               ; samplesPerHiCycle
  Poke.w mem+32,Int(rate+0.5)        ; samplesPerSec
  Poke.b mem+34,1                    ; ctOctave
  Poke.b mem+35,0                    ; sCompression: none
  Poke.l mem+36,$10000               ; volume: 1.0
  Poke.l mem+40,$4E414D45            ; "NAME"
  Poke.l mem+44,Len(n$)
  For i=1 To Len(n$) : Poke.b mem+47+i,Asc(Mid$(n$,i,1)) : Next
  Poke.l mem+hl-8,$424F4459          ; "BODY"
  Poke.l mem+hl-4,body
  For i=0 To body-1 : Poke.b mem+hl+i,smp(i) : Next
  ok=False
  If WriteFile(0,f$)
    WriteMem 0,mem,hl+body
    CloseFile 0
    ok=True
  EndIf
  FreeMem mem,hl+body
  Function Return ok
End Function

; ----------------------------------------------------------- the window

; draws the sound into the window: the part that plays once dark, the
; loop light, a marker where the loop starts
Statement drawsound{}
  Shared smp(),sstart,slen,info$
  WBox 10,88,409,152,0
  total.l=sstart+slen
  ox.w=10 : oy.w=120-smp(0)/4
  For x=11 To 409
    i.l=(x-10)*total/400
    y.w=120-smp(i)/4
    If i<sstart Then c=2 Else c=1
    WLine ox,oy,x,y,c
    ox=x : oy=y
  Next
  If sstart>0 Then sx.l=10+sstart*400/total : WLine sx,88,sx,152,3
  WLocate 10,146 : Print LSet$(info$,50)
End Statement

Statement showstate{t$}
  WLocate 10,158 : Print LSet$(t$,50)
End Statement

; everything that changes when the sound changes
Statement newsound{}
  Shared auto,info$,wave,wname$()
  makesound{}
  putsound{}
  drawsound{}
  If auto
    DefaultOutput : NPrint wname$(wave),": ",info$ : WindowOutput 0
  EndIf
End Statement

; ------------------------------------------------------------- start

endafter=0 : tofile$="" : auto=False
If NumPars>0 Then endafter=Val(Par$(1)) : auto=True
If NumPars>1 Then tofile$=Par$(2)

InitSound 1,2                        ; two samples of silence

; the texts have one length: a shorter text drawn over a longer one leaves its end
TextGadget 0,60,14,0,1,"  Sine  | Square |  Saw   |Triangle| Noise  | Organ  | Guitar "
TextGadget 0,190,14,0,2,"Play"
TextGadget 0,236,14,0,3,"Stop"
TextGadget 0,282,14,0,4,"Riff"
TextGadget 0,328,14,0,5,"Save"
PropGadget 0,60,34,64,10,150,9       ; duty, horizontal
PropGadget 0,60,50,64,11,150,9       ; pitch
PropGadget 0,60,66,64,12,150,9       ; tempo
For h=1 To 6                         ; the levels, vertical
  PropGadget 0,236+h*24,34,128,19+h,12,40
Next

; the longest item ends in spaces: the width of a menu is that of its longest
; text, and the shortcut (Amiga key and letter) is drawn over its right end
MenuTitle 0,0,"Project"
MenuItem 0,0,0,0,"Save 8SVX...     ","S"
MenuItem 0,0,0,1,"Quit","Q"

FindScreen 0
Window 0,20,14,420,180,#flags,"Wave generator",1,2,0
SetMenu 0
WLocate 10,3 : Print "Wave"
WLocate 10,23 : Print "Duty"
WLocate 10,39 : Print "Pitch"
WLocate 10,55 : Print "Tempo"
WLocate 260,66 : Print "Harmonics"
SetHProp 0,10,0.5,0.1 : Redraw 0,10       ; duty 50%
SetHProp 0,11,0.5714,0.05 : Redraw 0,11  ; pitch 0
SetHProp 0,12,0.3334,0.1 : Redraw 0,12   ; 120 beats a minute
For h=1 To 6
  SetVProp 0,19+h,1-lv(h)/15,0.1 : Redraw 0,19+h
Next
MaxLen path$=160 : MaxLen fname$=64

; the CLI test run: every waveform once
If auto
  For w=0 To 6
    wave=w : newsound{}
  Next
  SetGadgetStatus 0,1,7 : Redraw 0,1
  riffon=True
Else
  newsound{}
EndIf
showstate{"Ready"}

done=False : dosave=False : ticks=0
Repeat
  ev.l=Event
  Select ev
    Case $40
      g=GadgetHit
      Select g
        Case 1                       ; a new waveform
          wave=GadgetStatus(0,1)-1 : newsound{}
          showstate{"Wave: "+wname$(wave)}
        Case 2
          riffon=False : vol=64
          SetPeriod 0,per(12+pitch) : LoopSound 0,1,vol
          showstate{"Playing"}
        Case 3
          riffon=False : Sound 1,1 : showstate{"Stopped"}
        Case 4
          riffon=True : riffpos=0 : rifftime=0 : showstate{"Riff"}
        Case 5
          dosave=True
        Case 10                      ; duty 5% to 95%
          duty=5+Int(HPropPot(0,10)*90)
          If wave=1 Then newsound{}
          showstate{"Duty "+Str$(duty)+"%"}
        Case 11                      ; pitch -12 to +9 semitones
          pitch=Int(HPropPot(0,11)*21+0.5)-12
          showstate{"Pitch "+Str$(pitch)+" semitones, period "+Str$(per(12+pitch))}
        Case 12                      ; tempo 60 to 240 beats a minute
          bpm=60+Int(HPropPot(0,12)*180)
          showstate{"Tempo "+Str$(bpm)}
        Default                      ; a level of a harmonic
          If g>=20 AND g<=25
            lv(g-19)=15-Int(VPropPot(0,g)*15+0.5)
            If wave=5 Then newsound{}
            showstate{"Harmonic "+Str$(g-19)+": "+Str$(lv(g-19))}
          EndIf
      End Select
    Case $100                        ; the menu
      If MenuHit=0 AND ItemHit=0 Then dosave=True
      If MenuHit=0 AND ItemHit=1 Then done=True
    Case $200
      done=True
  End Select
  If dosave
    dosave=False
    f$=FileRequest$("Save the sound as 8SVX",path$,fname$)
    If f$<>""
      If writesvx{f$} Then showstate{"Saved "+f$} Else showstate{"Can't save "+f$}
    EndIf
  EndIf
  If ev=0
    VWait : ticks+1
    ; the riff: one note every eighth note, fading like a string
    If riffon
      rifftime-1
      If rifftime<=0
        n=riff(riffpos)
        If n>=0
          vol=64 : SetPeriod 0,per(QLimit(12+pitch+n,0,33)) : LoopSound 0,1,vol
        Else
          Sound 1,1
        EndIf
        riffpos=(riffpos+1) AND 15
        rifftime=1500/bpm
      EndIf
    EndIf
    If vol>0 AND (riffon OR wave=6)
      vol=vol*15/16 : Volume 1,vol
    EndIf
  EndIf
  If endafter>0 AND ticks>=endafter*50 Then done=True
Until done

Sound 1,1                            ; silence
CloseWindow 0
DefaultOutput
If tofile$<>""
  If writesvx{tofile$} Then NPrint "Saved ",tofile$ Else NPrint "Can't save ",tofile$
EndIf
End
