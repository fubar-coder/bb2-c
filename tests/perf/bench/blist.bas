; blist - perf benchmark: the RWE userlibs rilinkedlistlib (a list of
; copies of a NEWTYPE variable: the per-element walk and copy of a game's
; object list) and riamosfunclib's memory and number commands.  List 0
; holds 50 nodes of a NEWTYPE of 8 bytes; NextListItem walks it from the
; first node (the value per call), GetListItem copies a node into the
; variable, AddListItem and DelListItem insert a node behind the current
; one and delete it again.  CopyLong copies 1000 longs, FillMem fills
; 4000 bytes, Min and Max of two Longs.  The value per call.
; @rwe rilinkedlistlib riamosfunclib
NEWTYPE .it
  a.l
  b.l
End NEWTYPE
DEFTYPE .it v
DEFTYPE .l
Dim t(9)
Dim src.l(1000),dst.l(1000)
For i=0 To 1000 : src(i)=i : Next
ps=&src(0) : pd=&dst(0)
a=1234 : b=5678
v\a=0 : v\b=0
r=InitList(0,v)
For i=1 To 50
  r=AddLastListItem(0) : v\a=i : v\b=i*2 : r=SetListItem(0,v)
Next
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
r=FirstListItem(0)
While NextListItem(0)
Wend
Next
Gosub tod : t(2)=tt-t0
r=FirstListItem(0) : r=NextListItem(0)
Gosub tod : t0=tt
For i=1 To 2000
r=GetListItem(0,v)
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r=AddListItem(0) : r=DelListItem(0)
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
CopyLong ps,pd,1000
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
FillMem pd,4000,0
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Min(a,b) : c=Max(a,b)
Next
Gosub tod : t(7)=tt-t0
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "nextlistitem ",t(2)," 200 50"
NPrint "getlistitem ",t(3)," 2000 1"
NPrint "addlistitem ",t(4)," 2000 1"
NPrint "copylong ",t(5)," 500 1"
NPrint "fillmem ",t(6)," 500 1"
NPrint "minmax ",t(7)," 2000 2"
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
