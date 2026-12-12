; memsrc - the synthetic source of the memory measurement (tests/memory,
; spec testing/memory-measurement): about 870 lines in procedures that use
; a typical set of libraries (strings, maths, files, windows, gadgets, menus,
; 2D graphics, lists, NewTypes, Data); it is compiled, never run
DEFTYPE .l
NEWTYPE .pos
  x.w
  y.w
End NEWTYPE
NEWTYPE .rec
  id.l
  name$
  pos.pos
  value.f
End NEWTYPE
Dim recs.rec(31)
Dim buf.l(255)
Dim List ll.l(100)
Dim tab.w(63)
fv.f=0 : lv.l=0 : r$=""

; procedure 1 of the memory test source: str, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function$ pstr1{a$,n.l}
  b$=UCase$(a$)+LCase$(a$)
  c$=Left$(b$,n)+Right$(b$,n+1)
  d$=Mid$(c$,2,n)+Mid$(a$,2)
  i.l=Instr(c$,"B")
  While i>0 AND i<Len(c$)
    c$=UnLeft$(c$,1)
    i=Instr(c$,"B",i)
  Wend
  e$=Str$(Len(d$)*3)+":"+Hex$(Asc(d$))+":"+Bin$(n)
  f$=String$("-",n)+Chr$(65+1)
  v.l=Val("37")+Val(Str$(n))
  If v>10
    f$=f$+UnRight$(e$,1)
  Else
    f$=e$+f$
  EndIf
  Function Return f$+d$
End Function

; procedure 2 of the memory test source: math, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.f pmath2{x.f,y.f}
  a.f=Sin(x)*Cos(y)+Tan(x/5)
  b.f=Sqr(Abs(a)+3)
  c.f=Exp(-Abs(b))+Log(b+1)
  d.f=ATan(c)+ASin(c/6)-ACos(c/7)
  For i.l=1 To 5
    a=a+Frac(b*i)+Int(c*i)
    If a>1000 Then a=a/4
  Next
  e.f=Log10(Abs(a)+1)+HSin(d/10)+HCos(d/10)
  q.q=a/9
  l.l=Sgn(e)*2+Rnd(12)
  Function Return e+q+l+b^2
End Function

; procedure 3 of the memory test source: flow, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pflow3{a.l,b.l}
  s.l=0 : t.w=0
  For i.l=a To b Step 1
    Select i MOD 6
      Case 0 : s=s+i
      Case 1
        s=s-i*2
      Case 2 : s=s|i
      Default
        s=s+(i LSL 1)
    End Select
  Next
  Repeat
    t+1 : s=s/2
  Until s<250 OR t>20
  While t>0
    s=s+t : t-1
  Wend
  If s<0 Then s=-s
  Function Return s&$FFFF
End Function

; procedure 4 of the memory test source: gfx, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgfx4{bm.l,c.l}
  Use BitMap bm
  Cls 0
  Boxf 4,4,44,34,c
  Box 6,6,64,54,c+1
  Line 4,0,296,199,c
  For i.l=0 To 8
    Plot i*6,i*3,c
    Circlef 100+i*5,80,i+2,c+i
  Next
  Circle 160,100,24,c
  Line 10,10,32,44,c+2
  p.l=Point(5,5)
  If p<>c
    Boxf 0,0,9,9,p
  EndIf
  GetaShape 4,0,0,16,16
  Blit 4,54,24
End Statement

; procedure 5 of the memory test source: file, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pfile5{f$,n.l}
  r.l=0
  If WriteFile(1,f$)
    FileOutput 1
    For i.l=1 To n
      NPrint "line ",i," of file 5"
    Next
    DefaultOutput
    CloseFile 1
  EndIf
  If ReadFile(1,f$)
    FileInput 1
    r=Lof(1)
    While NOT Eof(1)
      a$=Edit$(80) : r=r+Len(a$)
    Wend
    DefaultInput
    CloseFile 1
  EndIf
  If Exists(f$) Then KillFile f$
  Function Return r
End Function

; procedure 6 of the memory test source: win, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pwin6{t$}
  Window 3,24,28,206,106,$100E,t$,1,2,2
  WLocate 6,6
  Print "Window 6"
  WColour 1,0
  WBox 6,20,46,50,2
  WLine 0,0,96,46,3
  WCls 0
  x.l=WindowX+WindowWidth : y.l=WindowY+WindowHeight
  NPrint x," ",y," ",InnerWidth," ",InnerHeight
  ev.l=Event
  If ev=$200
    NPrint "close ",EventWindow
  EndIf
  WTitle t$,"Memory 6"
  CloseWindow 3
End Statement

; procedure 7 of the memory test source: gad, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgad7{s$}
  TextGadget 1,17,20,0,1,"OK|Cancel"
  TextGadget 1,87,20,0,2,"Help 7"
  StringGadget 1,10,40,0,3,47,127
  PropGadget 1,10,60,$40,4,107,10
  SetString 1,3,s$
  Window 5,20,20,300,120,$100E,"Gadgets 7",1,2,1
  ev.l=WaitEvent
  Select ev
    Case $40
      g.l=GadgetHit
      If g=3 Then a$=StringText$(1,3)
    Case $200
      NPrint "closed"
  End Select
  Toggle 1,1
  Redraw 5,1
  CloseWindow 5
End Statement

; procedure 8 of the memory test source: list, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l plist8{n.l}
  SHARED ll()
  ClearList ll()
  For i.l=1 To n
    If AddItem(ll()) Then ll()=i*9
  Next
  s.l=0
  ResetList ll()
  While NextItem(ll())
    s=s+ll()
    If ll() MOD 2=0 Then KillItem ll()
  Wend
  If FirstItem(ll()) Then s=s+ll()
  If LastItem(ll()) Then s=s-ll()
  Function Return s
End Function

; procedure 9 of the memory test source: newtype, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l prec9{p.l}
  SHARED recs()
  USEPATH recs(p)
  \id=p*10
  \name="record 9"
  \pos\x=p+9 : \pos\y=p-9
  \value=p*10
  s.l=0
  For i.l=0 To 30
    s=s+recs(i)\id+recs(i)\pos\x
    If recs(i)\value>9 Then s=s+1
  Next
  *r.rec=&recs(p)
  s=s+*r\pos\y+Len(*r\name)
  Function Return s
End Function

; procedure 10 of the memory test source: mem, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pmem10{n.l}
  SHARED buf()
  a.l=&buf(0)
  For i.l=0 To n-1
    Poke.b a+i,i+10
  Next
  Poke.w a+20,$2B66
  Poke.l a+40,$499602D2
  s.l=Peek.b(a+1)+Peek.w(a+20)+Peek.l(a+40)
  Poke$ a+100,"peek 10"
  b$=Peek$(a+100)
  s=s+Len(b$)
  Function Return s
End Function

; procedure 11 of the memory test source: data, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pdat11{m.l}
  Restore dat11
  Read c.l
  s.l=0
  For i.l=1 To c
    Read v.l
    s=s+v
  Next
  Function Return s
  dat11:
  Data.l 4
  Data.l 11,22
  Data.l 33,44
End Function

; procedure 12 of the memory test source: menu, the variant 1 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pmenu12{m.l}
  MenuTitle 0,0,"Project"
  MenuItem 0,0,0,0,"Open","O"
  MenuItem 0,0,0,1,"Save","S"
  MenuItem 0,1,0,2,"Toggle 12"
  MenuItem 0,0,0,3,"Quit","Q"
  MenuTitle 0,1,"Edit"
  MenuItem 0,0,1,0,"Cut","X"
  MenuItem 0,0,1,1,"Copy","C"
  SubItem 0,0,1,2,0,"Sub 12"
  SetMenu 0
  ev.l=Event
  If ev=$100
    NPrint "menu ",MenuHit," ",ItemHit," ",SubHit
  EndIf
End Statement

; procedure 13 of the memory test source: str, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function$ pstr13{a$,n.l}
  b$=UCase$(a$)+LCase$(a$)
  c$=Left$(b$,n)+Right$(b$,n+1)
  d$=Mid$(c$,2,n)+Mid$(a$,2)
  i.l=Instr(c$,"B")
  While i>0 AND i<Len(c$)
    c$=UnLeft$(c$,1)
    i=Instr(c$,"B",i)
  Wend
  e$=Str$(Len(d$)*15)+":"+Hex$(Asc(d$))+":"+Bin$(n)
  f$=String$("-",n)+Chr$(65+13)
  v.l=Val("481")+Val(Str$(n))
  If v>130
    f$=f$+UnRight$(e$,1)
  Else
    f$=e$+f$
  EndIf
  Function Return f$+d$
End Function

; procedure 14 of the memory test source: math, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.f pmath14{x.f,y.f}
  a.f=Sin(x)*Cos(y)+Tan(x/17)
  b.f=Sqr(Abs(a)+15)
  c.f=Exp(-Abs(b))+Log(b+1)
  d.f=ATan(c)+ASin(c/18)-ACos(c/19)
  For i.l=1 To 17
    a=a+Frac(b*i)+Int(c*i)
    If a>1000 Then a=a/16
  Next
  e.f=Log10(Abs(a)+1)+HSin(d/10)+HCos(d/10)
  q.q=a/21
  l.l=Sgn(e)*14+Rnd(24)
  Function Return e+q+l+b^2
End Function

; procedure 15 of the memory test source: flow, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pflow15{a.l,b.l}
  s.l=0 : t.w=0
  For i.l=a To b Step 1
    Select i MOD 3
      Case 0 : s=s+i
      Case 1
        s=s-i*2
      Case 2 : s=s|i
      Default
        s=s+(i LSL 1)
    End Select
  Next
  Repeat
    t+1 : s=s/2
  Until s<850 OR t>20
  While t>0
    s=s+t : t-1
  Wend
  If s<0 Then s=-s
  Function Return s&$FFFF
End Function

; procedure 16 of the memory test source: gfx, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgfx16{bm.l,c.l}
  Use BitMap bm
  Cls 0
  Boxf 16,16,56,46,c
  Box 18,18,76,66,c+1
  Line 16,0,284,199,c
  For i.l=0 To 8
    Plot i*3,i*3,c
    Circlef 100+i*5,80,i+2,c+i
  Next
  Circle 160,100,36,c
  Line 10,10,68,56,c+2
  p.l=Point(17,17)
  If p<>c
    Boxf 0,0,21,21,p
  EndIf
  GetaShape 0,0,0,16,16
  Blit 0,66,36
End Statement

; procedure 17 of the memory test source: file, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pfile17{f$,n.l}
  r.l=0
  If WriteFile(1,f$)
    FileOutput 1
    For i.l=1 To n
      NPrint "line ",i," of file 17"
    Next
    DefaultOutput
    CloseFile 1
  EndIf
  If ReadFile(1,f$)
    FileInput 1
    r=Lof(1)
    While NOT Eof(1)
      a$=Edit$(80) : r=r+Len(a$)
    Wend
    DefaultInput
    CloseFile 1
  EndIf
  If Exists(f$) Then KillFile f$
  Function Return r
End Function

; procedure 18 of the memory test source: win, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pwin18{t$}
  Window 3,72,64,218,118,$100E,t$,1,2,2
  WLocate 8,2
  Print "Window 18"
  WColour 1,0
  WBox 18,20,58,50,2
  WLine 0,0,108,58,3
  WCls 0
  x.l=WindowX+WindowWidth : y.l=WindowY+WindowHeight
  NPrint x," ",y," ",InnerWidth," ",InnerHeight
  ev.l=Event
  If ev=$200
    NPrint "close ",EventWindow
  EndIf
  WTitle t$,"Memory 18"
  CloseWindow 3
End Statement

; procedure 19 of the memory test source: gad, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgad19{s$}
  TextGadget 1,29,20,0,1,"OK|Cancel"
  TextGadget 1,99,20,0,2,"Help 19"
  StringGadget 1,10,40,0,3,59,139
  PropGadget 1,10,60,$40,4,119,10
  SetString 1,3,s$
  Window 5,20,20,300,120,$100E,"Gadgets 19",1,2,1
  ev.l=WaitEvent
  Select ev
    Case $40
      g.l=GadgetHit
      If g=3 Then a$=StringText$(1,3)
    Case $200
      NPrint "closed"
  End Select
  Toggle 1,1
  Redraw 5,1
  CloseWindow 5
End Statement

; procedure 20 of the memory test source: list, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l plist20{n.l}
  SHARED ll()
  ClearList ll()
  For i.l=1 To n
    If AddItem(ll()) Then ll()=i*21
  Next
  s.l=0
  ResetList ll()
  While NextItem(ll())
    s=s+ll()
    If ll() MOD 2=0 Then KillItem ll()
  Wend
  If FirstItem(ll()) Then s=s+ll()
  If LastItem(ll()) Then s=s-ll()
  Function Return s
End Function

; procedure 21 of the memory test source: newtype, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l prec21{p.l}
  SHARED recs()
  USEPATH recs(p)
  \id=p*22
  \name="record 21"
  \pos\x=p+21 : \pos\y=p-21
  \value=p*22
  s.l=0
  For i.l=0 To 30
    s=s+recs(i)\id+recs(i)\pos\x
    If recs(i)\value>21 Then s=s+1
  Next
  *r.rec=&recs(p)
  s=s+*r\pos\y+Len(*r\name)
  Function Return s
End Function

; procedure 22 of the memory test source: mem, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pmem22{n.l}
  SHARED buf()
  a.l=&buf(0)
  For i.l=0 To n-1
    Poke.b a+i,i+22
  Next
  Poke.w a+44,$5F7A
  Poke.l a+24,$A1E39FCE
  s.l=Peek.b(a+1)+Peek.w(a+44)+Peek.l(a+24)
  Poke$ a+100,"peek 22"
  b$=Peek$(a+100)
  s=s+Len(b$)
  Function Return s
End Function

; procedure 23 of the memory test source: data, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pdat23{m.l}
  Restore dat23
  Read c.l
  s.l=0
  For i.l=1 To c
    Read v.l
    s=s+v
  Next
  Function Return s
  dat23:
  Data.l 4
  Data.l 23,46
  Data.l 69,92
End Function

; procedure 24 of the memory test source: menu, the variant 2 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pmenu24{m.l}
  MenuTitle 0,0,"Project"
  MenuItem 0,0,0,0,"Open","O"
  MenuItem 0,0,0,1,"Save","S"
  MenuItem 0,1,0,2,"Toggle 24"
  MenuItem 0,0,0,3,"Quit","Q"
  MenuTitle 0,1,"Edit"
  MenuItem 0,0,1,0,"Cut","X"
  MenuItem 0,0,1,1,"Copy","C"
  SubItem 0,0,1,2,0,"Sub 24"
  SetMenu 0
  ev.l=Event
  If ev=$100
    NPrint "menu ",MenuHit," ",ItemHit," ",SubHit
  EndIf
End Statement

; procedure 25 of the memory test source: str, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function$ pstr25{a$,n.l}
  b$=UCase$(a$)+LCase$(a$)
  c$=Left$(b$,n)+Right$(b$,n+1)
  d$=Mid$(c$,2,n)+Mid$(a$,2)
  i.l=Instr(c$,"B")
  While i>0 AND i<Len(c$)
    c$=UnLeft$(c$,1)
    i=Instr(c$,"B",i)
  Wend
  e$=Str$(Len(d$)*27)+":"+Hex$(Asc(d$))+":"+Bin$(n)
  f$=String$("-",n)+Chr$(65+25)
  v.l=Val("925")+Val(Str$(n))
  If v>250
    f$=f$+UnRight$(e$,1)
  Else
    f$=e$+f$
  EndIf
  Function Return f$+d$
End Function

; procedure 26 of the memory test source: math, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.f pmath26{x.f,y.f}
  a.f=Sin(x)*Cos(y)+Tan(x/29)
  b.f=Sqr(Abs(a)+27)
  c.f=Exp(-Abs(b))+Log(b+1)
  d.f=ATan(c)+ASin(c/30)-ACos(c/31)
  For i.l=1 To 29
    a=a+Frac(b*i)+Int(c*i)
    If a>1000 Then a=a/28
  Next
  e.f=Log10(Abs(a)+1)+HSin(d/10)+HCos(d/10)
  q.q=a/33
  l.l=Sgn(e)*26+Rnd(36)
  Function Return e+q+l+b^2
End Function

; procedure 27 of the memory test source: flow, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pflow27{a.l,b.l}
  s.l=0 : t.w=0
  For i.l=a To b Step 1
    Select i MOD 5
      Case 0 : s=s+i
      Case 1
        s=s-i*2
      Case 2 : s=s|i
      Default
        s=s+(i LSL 1)
    End Select
  Next
  Repeat
    t+1 : s=s/2
  Until s<1450 OR t>20
  While t>0
    s=s+t : t-1
  Wend
  If s<0 Then s=-s
  Function Return s&$FFFF
End Function

; procedure 28 of the memory test source: gfx, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgfx28{bm.l,c.l}
  Use BitMap bm
  Cls 0
  Boxf 28,28,68,58,c
  Box 30,30,88,78,c+1
  Line 28,0,272,199,c
  For i.l=0 To 8
    Plot i*5,i*3,c
    Circlef 100+i*5,80,i+2,c+i
  Next
  Circle 160,100,48,c
  Line 10,10,104,68,c+2
  p.l=Point(29,29)
  If p<>c
    Boxf 0,0,13,13,p
  EndIf
  GetaShape 4,0,0,16,16
  Blit 4,78,48
End Statement

; procedure 29 of the memory test source: file, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pfile29{f$,n.l}
  r.l=0
  If WriteFile(1,f$)
    FileOutput 1
    For i.l=1 To n
      NPrint "line ",i," of file 29"
    Next
    DefaultOutput
    CloseFile 1
  EndIf
  If ReadFile(1,f$)
    FileInput 1
    r=Lof(1)
    While NOT Eof(1)
      a$=Edit$(80) : r=r+Len(a$)
    Wend
    DefaultInput
    CloseFile 1
  EndIf
  If Exists(f$) Then KillFile f$
  Function Return r
End Function

; procedure 30 of the memory test source: win, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pwin30{t$}
  Window 3,120,100,230,130,$100E,t$,1,2,2
  WLocate 0,6
  Print "Window 30"
  WColour 1,0
  WBox 30,20,70,50,2
  WLine 0,0,120,70,3
  WCls 0
  x.l=WindowX+WindowWidth : y.l=WindowY+WindowHeight
  NPrint x," ",y," ",InnerWidth," ",InnerHeight
  ev.l=Event
  If ev=$200
    NPrint "close ",EventWindow
  EndIf
  WTitle t$,"Memory 30"
  CloseWindow 3
End Statement

; procedure 31 of the memory test source: gad, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pgad31{s$}
  TextGadget 1,41,20,0,1,"OK|Cancel"
  TextGadget 1,111,20,0,2,"Help 31"
  StringGadget 1,10,40,0,3,71,151
  PropGadget 1,10,60,$40,4,131,10
  SetString 1,3,s$
  Window 5,20,20,300,120,$100E,"Gadgets 31",1,2,1
  ev.l=WaitEvent
  Select ev
    Case $40
      g.l=GadgetHit
      If g=3 Then a$=StringText$(1,3)
    Case $200
      NPrint "closed"
  End Select
  Toggle 1,1
  Redraw 5,1
  CloseWindow 5
End Statement

; procedure 32 of the memory test source: list, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l plist32{n.l}
  SHARED ll()
  ClearList ll()
  For i.l=1 To n
    If AddItem(ll()) Then ll()=i*33
  Next
  s.l=0
  ResetList ll()
  While NextItem(ll())
    s=s+ll()
    If ll() MOD 2=0 Then KillItem ll()
  Wend
  If FirstItem(ll()) Then s=s+ll()
  If LastItem(ll()) Then s=s-ll()
  Function Return s
End Function

; procedure 33 of the memory test source: newtype, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l prec33{p.l}
  SHARED recs()
  USEPATH recs(p)
  \id=p*34
  \name="record 33"
  \pos\x=p+33 : \pos\y=p-33
  \value=p*34
  s.l=0
  For i.l=0 To 30
    s=s+recs(i)\id+recs(i)\pos\x
    If recs(i)\value>33 Then s=s+1
  Next
  *r.rec=&recs(p)
  s=s+*r\pos\y+Len(*r\name)
  Function Return s
End Function

; procedure 34 of the memory test source: mem, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pmem34{n.l}
  SHARED buf()
  a.l=&buf(0)
  For i.l=0 To n-1
    Poke.b a+i,i+34
  Next
  Poke.w a+4,$938E
  Poke.l a+8,$FA313CCA
  s.l=Peek.b(a+1)+Peek.w(a+4)+Peek.l(a+8)
  Poke$ a+100,"peek 34"
  b$=Peek$(a+100)
  s=s+Len(b$)
  Function Return s
End Function

; procedure 35 of the memory test source: data, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pdat35{m.l}
  Restore dat35
  Read c.l
  s.l=0
  For i.l=1 To c
    Read v.l
    s=s+v
  Next
  Function Return s
  dat35:
  Data.l 4
  Data.l 35,70
  Data.l 105,140
End Function

; procedure 36 of the memory test source: menu, the variant 3 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Statement pmenu36{m.l}
  MenuTitle 0,0,"Project"
  MenuItem 0,0,0,0,"Open","O"
  MenuItem 0,0,0,1,"Save","S"
  MenuItem 0,1,0,2,"Toggle 36"
  MenuItem 0,0,0,3,"Quit","Q"
  MenuTitle 0,1,"Edit"
  MenuItem 0,0,1,0,"Cut","X"
  MenuItem 0,0,1,1,"Copy","C"
  SubItem 0,0,1,2,0,"Sub 36"
  SetMenu 0
  ev.l=Event
  If ev=$100
    NPrint "menu ",MenuHit," ",ItemHit," ",SubHit
  EndIf
End Statement

; procedure 37 of the memory test source: str, the variant 4 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function$ pstr37{a$,n.l}
  b$=UCase$(a$)+LCase$(a$)
  c$=Left$(b$,n)+Right$(b$,n+1)
  d$=Mid$(c$,2,n)+Mid$(a$,2)
  i.l=Instr(c$,"B")
  While i>0 AND i<Len(c$)
    c$=UnLeft$(c$,1)
    i=Instr(c$,"B",i)
  Wend
  e$=Str$(Len(d$)*39)+":"+Hex$(Asc(d$))+":"+Bin$(n)
  f$=String$("-",n)+Chr$(65+11)
  v.l=Val("1369")+Val(Str$(n))
  If v>370
    f$=f$+UnRight$(e$,1)
  Else
    f$=e$+f$
  EndIf
  Function Return f$+d$
End Function

; procedure 38 of the memory test source: math, the variant 4 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.f pmath38{x.f,y.f}
  a.f=Sin(x)*Cos(y)+Tan(x/41)
  b.f=Sqr(Abs(a)+39)
  c.f=Exp(-Abs(b))+Log(b+1)
  d.f=ATan(c)+ASin(c/42)-ACos(c/43)
  For i.l=1 To 41
    a=a+Frac(b*i)+Int(c*i)
    If a>1000 Then a=a/40
  Next
  e.f=Log10(Abs(a)+1)+HSin(d/10)+HCos(d/10)
  q.q=a/45
  l.l=Sgn(e)*38+Rnd(48)
  Function Return e+q+l+b^2
End Function

; procedure 39 of the memory test source: flow, the variant 4 of its kind,
; with its own constants, so that no two procedures of the source compile to the same code and each library is used
Function.l pflow39{a.l,b.l}
  s.l=0 : t.w=0
  For i.l=a To b Step 1
    Select i MOD 7
      Case 0 : s=s+i
      Case 1
        s=s-i*2
      Case 2 : s=s|i
      Default
        s=s+(i LSL 1)
    End Select
  Next
  Repeat
    t+1 : s=s/2
  Until s<2050 OR t>20
  While t>0
    s=s+t : t-1
  Wend
  If s<0 Then s=-s
  Function Return s&$FFFF
End Function

; the main program
WbToScreen 0
BitMap 0,320,200,3
For i=0 To 63 : tab(i)=i*i : Next
r$=pstr1{"Memory test 1",3}
NPrint r$
fv=pmath2{2.5,3.25}
NPrint fv
lv=pflow3{3,100}
NPrint lv
pgfx4{0,5}
lv=pfile5{"RAM:memtest5.txt",8}
NPrint lv
pwin6{"Test window 6"}
pgad7{"gadget text 7"}
lv=plist8{18}
NPrint lv
lv=prec9{9}
NPrint lv
lv=pmem10{30}
NPrint lv
lv=pdat11{11}
NPrint lv
pmenu12{12}
r$=pstr13{"Memory test 13",5}
NPrint r$
fv=pmath14{14.5,15.25}
NPrint fv
lv=pflow15{15,340}
NPrint lv
pgfx16{0,3}
lv=pfile17{"RAM:memtest17.txt",20}
NPrint lv
pwin18{"Test window 18"}
pgad19{"gadget text 19"}
lv=plist20{30}
NPrint lv
lv=prec21{21}
NPrint lv
lv=pmem22{42}
NPrint lv
lv=pdat23{23}
NPrint lv
pmenu24{24}
r$=pstr25{"Memory test 25",2}
NPrint r$
fv=pmath26{26.5,27.25}
NPrint fv
lv=pflow27{27,580}
NPrint lv
pgfx28{0,1}
lv=pfile29{"RAM:memtest29.txt",32}
NPrint lv
pwin30{"Test window 30"}
pgad31{"gadget text 31"}
lv=plist32{42}
NPrint lv
lv=prec33{3}
NPrint lv
lv=pmem34{54}
NPrint lv
lv=pdat35{35}
NPrint lv
pmenu36{36}
r$=pstr37{"Memory test 37",4}
NPrint r$
fv=pmath38{38.5,39.25}
NPrint fv
lv=pflow39{39,820}
NPrint lv
End
