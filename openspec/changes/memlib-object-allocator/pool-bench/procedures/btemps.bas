; Additional procedure cases for the memlib timing experiment.
; One warmup call before each loop. Check the last result after timing.
DEFTYPE .l
Dim t(9)
c=0
bad=0
Function.l pnumbers{n.l}
  x.l=n+2
  y.l=x*3
  Function Return y+5
End Function
Function.l plocal{}
  u$="1234567"
  Function Return Len(u$)
End Function
Function.l pfour{}
  u$="1234567"
  v$="2345678"
  w$="3456789"
  x$="4567890"
  Function Return Len(u$)+Len(v$)+Len(w$)+Len(x$)
End Function
Function$ ptext{n.l}
  Function Return "["+String$("x",n)+"]"
End Function
Function.l pstore{n.l}
  u$="pre"+ptext{n}+"!"
  Function Return Len(u$)
End Function
Function.l pjoin{s$}
  u$=s$+"!"
  Function Return Len(u$)
End Function
Function.l pwide{s$}
  u$=s$+":"+s$
  Function Return Len(u$)
End Function
Function.l pstep{s$}
  u$="X"
  u$=u$+s$
  u$=u$+s$
  Function Return Len(u$)
End Function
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
c=plocal{}
Gosub tod : t0=tt
For i=1 To 2000
c=plocal{}
Next
Gosub tod : t(2)=tt-t0
If c<>7 Then bad=bad+1
c=pnumbers{4}
Gosub tod : t0=tt
For i=1 To 2000
c=pnumbers{4}
Next
Gosub tod : t(3)=tt-t0
If c<>23 Then bad=bad+1
c=pfour{}
Gosub tod : t0=tt
For i=1 To 2000
c=pfour{}
Next
Gosub tod : t(4)=tt-t0
If c<>28 Then bad=bad+1
c=Len("pre"+ptext{5}+"!")
Gosub tod : t0=tt
For i=1 To 2000
c=Len("pre"+ptext{5}+"!")
Next
Gosub tod : t(5)=tt-t0
If c<>11 Then bad=bad+1
c=pstore{5}
Gosub tod : t0=tt
For i=1 To 2000
c=pstore{5}
Next
Gosub tod : t(6)=tt-t0
If c<>11 Then bad=bad+1
a$="Hello, World of Blitz"
c=pjoin{a$}
Gosub tod : t0=tt
For i=1 To 2000
c=pjoin{a$}
Next
Gosub tod : t(7)=tt-t0
If c<>22 Then bad=bad+1
c=pwide{a$}
Gosub tod : t0=tt
For i=1 To 2000
c=pwide{a$}
Next
Gosub tod : t(8)=tt-t0
If c<>43 Then bad=bad+1
c=pstep{a$}
Gosub tod : t0=tt
For i=1 To 2000
c=pstep{a$}
Next
Gosub tod : t(9)=tt-t0
If c<>43 Then bad=bad+1
VWait 2
AMIGA
If bad<>0 Then NPrint "BAD RESULT ",bad
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "local16 ",t(2)," 2000 1"
NPrint "numbers ",t(3)," 2000 1"
NPrint "four ",t(4)," 2000 1"
NPrint "scratch ",t(5)," 2000 1"
NPrint "store ",t(6)," 2000 1"
NPrint "join ",t(7)," 2000 1"
NPrint "wide ",t(8)," 2000 1"
NPrint "step ",t(9)," 2000 1"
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
