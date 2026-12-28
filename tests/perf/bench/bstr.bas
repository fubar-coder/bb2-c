; bstr - perf benchmark: strings, Read, lists, Sort (with Len and Asc of an
; element and a field, Instr of two variables and Cvi: the candidates of
; compiler-intrinsics)
; Behind them (their set-up after the older loops): Replace$, LCase$,
; StripLead$, LSet$, Centre$, Mkl$, Cvl, Peeks$, Str$ of a Quick and of a
; Float under Format, Sort of a Word and a string array, PrevItem, LastItem,
; AddLast, PushItem/PopItem and SortList
; Last, the forms of string-direct-paths: a literal and an element assigned
; and joined, a comparison with a literal and of two elements, Len and Asc
; through a pointer, of a NewType array element and of a List element
DEFTYPE .l
NEWTYPE .rec
  id.w
  name$
End NEWTYPE
Dim t(54)
a=123456 : c=0
a$="Hello, World of Blitz" : b$="Hello, World of Blitz" : n$="12345"
r$=String$(" ",80)
Dim List ll.l(100)
For i=1 To 50
If AddItem(ll()) Then ll()=i
Next
Dim sa.l(200)
For i=0 To 200 : sa(i)=i*3 : Next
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
For i=1 To 2000
r$=a$
Next
Gosub tod : t(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Mid$(a$,3,5)
Next
Gosub tod : t(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Left$(a$,5)
Next
Gosub tod : t(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Right$(a$,5)
Next
Gosub tod : t(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Str$(a)
Next
Gosub tod : t(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Val(n$)
Next
Gosub tod : t(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(a$)
Next
Gosub tod : t(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Chr$(65)
Next
Gosub tod : t(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(a$)
Next
Gosub tod : t(10)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Instr(a$,"Blitz")
Next
Gosub tod : t(11)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=UCase$(a$)
Next
Gosub tod : t(12)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Hex$(a)
Next
Gosub tod : t(13)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=a$+b$
Next
Gosub tod : t(14)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If a$=b$ Then c=1
Next
Gosub tod : t(15)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=String$("a",20)
Next
Gosub tod : t(16)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
Restore dd : Read c,c,c,c
Next
Gosub tod : t(17)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
ResetList ll()
While NextItem(ll())
Wend
Next
Gosub tod : t(18)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
ResetList ll()
If AddItem(ll()) Then KillItem ll()
Next
Gosub tod : t(19)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
ResetList ll()
Next
Gosub tod : t(20)=tt-t0
Gosub tod : t0=tt
For i=1 To 50
Sort sa()
Next
Gosub tod : t(21)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Bin$(a)
Next
Gosub tod : t(22)=tt-t0
n$="The quick brown fox jumps over the lazy dog, then naps again"
Gosub tod : t0=tt
For i=1 To 2000
r$=Mid$(n$,3,40)
Next
Gosub tod : t(23)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Right$(n$,40)
Next
Gosub tod : t(24)=tt-t0
s1$=String$("a",10) : s2$=String$("a",100) : s3$=String$("a",1000)
Gosub tod : t0=tt
For i=1 To 2000
c=Len(s1$)
Next
Gosub tod : t(25)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(s2$)
Next
Gosub tod : t(26)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(s3$)
Next
Gosub tod : t(27)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(s1$)
Next
Gosub tod : t(28)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(s2$)
Next
Gosub tod : t(29)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(s3$)
Next
Gosub tod : t(30)=tt-t0
Dim s$(5) : s$(3)="Hello, World of Blitz" : rr.rec\name="Hello, World of Blitz"
f$="Blitz" : m$=Mki$(1234)
Gosub tod : t0=tt
For i=1 To 2000
c=Len(s$(3))
Next
Gosub tod : t(31)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(s$(3))
Next
Gosub tod : t(32)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(rr\name)
Next
Gosub tod : t(33)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(rr\name)
Next
Gosub tod : t(34)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Instr(a$,f$)
Next
Gosub tod : t(35)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Cvi(m$)
Next
Gosub tod : t(36)=tt-t0
sp$="     Hello, World of Blitz" : ml$=Mkl$(123456) : q.q=1234.5678 : f.f=1234.5678 : p=&a$
Dim sw.w(200) : For i=0 To 200 : sw(i)=1000-i*3 : Next
Dim ss$(50) : For i=0 To 50 : ss$(i)="Item "+Str$(1000-i*7) : Next
Gosub tod : t0=tt
For i=1 To 2000
r$=Replace$(a$,"World","Earth")
Next
Gosub tod : t(37)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=LCase$(a$)
Next
Gosub tod : t(38)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=StripLead$(sp$,32)
Next
Gosub tod : t(39)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=LSet$(a$,30)
Next
Gosub tod : t(40)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Centre$(a$,30)
Next
Gosub tod : t(41)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Mkl$(a)
Next
Gosub tod : t(42)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Cvl(ml$)
Next
Gosub tod : t(43)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Peeks$(p,20)
Next
Gosub tod : t(44)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=Str$(q)
Next
Gosub tod : t(45)=tt-t0
Format "#####.##"
Gosub tod : t0=tt
For i=1 To 2000
r$=Str$(f)
Next
Gosub tod : t(46)=tt-t0
Format ""
Gosub tod : t0=tt
For i=1 To 50
Sort sw()
Next
Gosub tod : t(47)=tt-t0
Gosub tod : t0=tt
For i=1 To 20
Sort ss$()
Next
Gosub tod : t(48)=tt-t0
Gosub tod : t0=tt
For i=1 To 500
LastItem ll()
While PrevItem(ll())
Wend
Next
Gosub tod : t(49)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
LastItem ll()
Next
Gosub tod : t(50)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If AddLast(ll()) Then KillItem ll()
Next
Gosub tod : t(51)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
PushItem ll() : PopItem ll()
Next
Gosub tod : t(52)=tt-t0
Gosub tod : t0=tt
For i=1 To 200
SortList ll(),0
Next
Gosub tod : t(53)=tt-t0
; the forms without a loop of their own of string-direct-paths, after the
; older loops and with their own set-up and times u()
Dim u(15),va.rec(5) : Dim List nl.rec(10)
k=3 : m=4 : s$(4)=a$ : va(3)\name=a$ : bx.rec\name=a$
If AddItem(nl()) Then nl()\name=a$
*pt.rec=&rr : *pc.rec=&bx
Gosub tod : t0=tt
For i=1 To 2000
r$="Hello, World of Blitz"
Next
Gosub tod : u(0)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$=s$(k)
Next
Gosub tod : u(1)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
r$="Greetings: "+a$
Next
Gosub tod : u(2)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
*pc\name=a$+b$
Next
Gosub tod : u(3)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If a$="Hello, World of Blitz" Then c=1
Next
Gosub tod : u(4)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
If s$(k)<s$(m) Then c=1
Next
Gosub tod : u(5)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(*pt\name)
Next
Gosub tod : u(6)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(*pt\name)
Next
Gosub tod : u(7)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(va(k)\name)
Next
Gosub tod : u(8)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(va(k)\name)
Next
Gosub tod : u(9)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Len(nl()\name)
Next
Gosub tod : u(10)=tt-t0
Gosub tod : t0=tt
For i=1 To 2000
c=Asc(nl()\name)
Next
Gosub tod : u(11)=tt-t0
Goto skipdata
dd:
Data.l 1,2,3,4
skipdata:
VWait 2
AMIGA
NPrint "empty ",t(0)," 20000 1"
NPrint "emptylong ",t(1)," 150000 1"
NPrint "asg_s ",t(2)," 2000 1"
NPrint "mid ",t(3)," 2000 1"
NPrint "left ",t(4)," 2000 1"
NPrint "right ",t(5)," 2000 1"
NPrint "str ",t(6)," 2000 1"
NPrint "val ",t(7)," 2000 1"
NPrint "len ",t(8)," 2000 1"
NPrint "chr ",t(9)," 2000 1"
NPrint "asc ",t(10)," 2000 1"
NPrint "instr ",t(11)," 2000 1"
NPrint "ucase ",t(12)," 2000 1"
NPrint "hex ",t(13)," 2000 1"
NPrint "concat ",t(14)," 2000 1"
NPrint "strcmp ",t(15)," 2000 1"
NPrint "string ",t(16)," 2000 1"
NPrint "read4 ",t(17)," 2000 1"
NPrint "nextitem51 ",t(18)," 500 51"
NPrint "addkill ",t(19)," 2000 1"
NPrint "resetlist ",t(20)," 2000 1"
NPrint "sort201 ",t(21)," 50 1"
NPrint "bin ",t(22)," 2000 1"
NPrint "midlong ",t(23)," 2000 1"
NPrint "rightlong ",t(24)," 2000 1"
NPrint "len10 ",t(25)," 2000 1"
NPrint "len100 ",t(26)," 2000 1"
NPrint "len1000 ",t(27)," 2000 1"
NPrint "asc10 ",t(28)," 2000 1"
NPrint "asc100 ",t(29)," 2000 1"
NPrint "asc1000 ",t(30)," 2000 1"
NPrint "lenel ",t(31)," 2000 1"
NPrint "ascel ",t(32)," 2000 1"
NPrint "lenfld ",t(33)," 2000 1"
NPrint "ascfld ",t(34)," 2000 1"
NPrint "instrv ",t(35)," 2000 1"
NPrint "cvi ",t(36)," 2000 1"
NPrint "replace ",t(37)," 2000 1"
NPrint "lcase ",t(38)," 2000 1"
NPrint "striplead ",t(39)," 2000 1"
NPrint "lset ",t(40)," 2000 1"
NPrint "centre ",t(41)," 2000 1"
NPrint "mkl ",t(42)," 2000 1"
NPrint "cvl ",t(43)," 2000 1"
NPrint "peeks ",t(44)," 2000 1"
NPrint "strq ",t(45)," 2000 1"
NPrint "strfmt ",t(46)," 2000 1"
NPrint "sortw ",t(47)," 50 1"
NPrint "sorts ",t(48)," 20 1"
NPrint "previtem ",t(49)," 500 50"
NPrint "lastitem ",t(50)," 2000 1"
NPrint "addlast ",t(51)," 2000 1"
NPrint "pushpop ",t(52)," 2000 1"
NPrint "sortlist ",t(53)," 200 1"
NPrint "asglit ",u(0)," 2000 1"
NPrint "asgel ",u(1)," 2000 1"
NPrint "concatlit ",u(2)," 2000 1"
NPrint "concatptr ",u(3)," 2000 1"
NPrint "strcmplit ",u(4)," 2000 1"
NPrint "strcmpel ",u(5)," 2000 1"
NPrint "lenptr ",u(6)," 2000 1"
NPrint "ascptr ",u(7)," 2000 1"
NPrint "lenaf ",u(8)," 2000 1"
NPrint "ascaf ",u(9)," 2000 1"
NPrint "lenlist ",u(10)," 2000 1"
NPrint "asclist ",u(11)," 2000 1"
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

