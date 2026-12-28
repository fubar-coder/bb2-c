; compiler-local-array-arg (#1456) - a library command that takes an array
; as name() gets the array's pointer from the global variables also when the
; array is local to a Statement or Function, whose variables lie below a4:
; the address is wrong, and with it the end of the array for Sort and
; FillArray.  ListBase (risortlib) gives the address it gets, so "address"
; shows the bug without touching the memory.
; Correct: a command works on a local array and List as on a global one.
DEFTYPE .l
NEWTYPE .gnode                          ; an item as GadTools reads it
  typ.w
  nm$
End NEWTYPE
NEWTYPE .rec
  k.l
  w.w
End NEWTYPE

; ------------------------------------------------- the address of an array
Function lineadr{n}
  Dim a.b(n)
  Dim b.w(n)
  Dim c.rec(n)
  Dim *d.rec(n)
  r=0
  If ListBase(a())<>&a(0) Then r+1
  If ListBase(b())<>&b(0) Then r+2
  If ListBase(c())<>&c(0) Then r+4
  *d(0)=$123456
  If Peek.l(ListBase(*d()))<>$123456 Then r+8
  p=&a(0)
  If n+(n*(n+(n*(n+(n*(ListBase(a())-p))))))<>n+n*(n+n*n) Then r+16
  Function Return r
End Function

Function manydims{n}
  Dim a.w(n,2)
  Dim b.l(n,2,n)
  r=0
  If ListBase(a())<>&a(0,0) Then r+1
  If ListBase(b())<>&b(0,0,0) Then r+2
  Function Return r
End Function

; -------------------------------------------------------------- the lists
Function addnext{n}                     ; the items in order as digits
  Dim List li.l(n)
  t=0
  For i=1 To n
    If AddItem(li()) Then li()=i
  Next
  ResetList li()
  While NextItem(li())
    t=t*10+li()
  Wend
  Function Return t
End Function

Function moves{}
  Dim List li.rec(9)
  t=0
  If AddLast(li()) Then li()\k=3
  If AddLast(li()) Then li()\k=1
  If AddFirst(li()) Then li()\k=2
  If FirstItem(li()) Then t=t*10+li()\k   ; 2
  If LastItem(li()) Then t=t*10+li()\k    ; 1
  PushItem li()
  If PrevItem(li()) Then t=t*10+li()\k    ; 3
  PopItem li()
  t=t*10+li()\k                           ; 1
  SortList li(),0
  ResetList li()
  While NextItem(li()) : t=t*10+li()\k : Wend   ; 123
  If FirstItem(li()) Then KillItem li()
  If FirstItem(li()) Then t=t*10+li()\k   ; 2
  ClearList li()
  If FirstItem(li()) Then t=0
  Function Return t
End Function

; ------------------------------------------------ the end address: Sort
Function inorder{n,m,o,s}               ; the elements in the wrong place
  Dim a.w(n)
  Dim b.w(n,m)
  Dim c.w(n,m,o)
  z=(n+1)*(m+1)*(o+1)-1
  If s=1 Then e=n
  If s=2 Then e=(n+1)*(m+1)-1
  If s=3 Then e=z
  p=0
  If s=1 Then p=&a(0)
  If s=2 Then p=&b(0,0)
  If s=3 Then p=&c(0,0,0)
  For i=0 To e
    Poke.w p+i+i,(i*7) MOD (e+1)-3
  Next
  If s=1 Then Sort a()
  If s=2 Then Sort b()
  If s=3 Then Sort c()
  r=0
  For i=0 To e
    If Peek.w(p+i+i)<>i-3 Then r+1
  Next
  Function Return r
End Function

Function$ words{d}
  Dim s$(3)
  s$(0)="pear" : s$(1)="fig" : s$(2)="plum" : s$(3)="apple"
  Sort s$()
  r$=""
  For i=0 To 3 : r$+s$(i)+" " : Next
  Function Return r$
End Function

Function five{f}
  Dim a.l(4)
  a(0)=5 : a(1)=3 : a(2)=1 : a(3)=4 : a(4)=2
  Sort a()
  t=0
  For i=0 To 4 : t=t*10+a(i) : Next
  Function Return t
End Function

; ------------------------------------------------------- called by itself
Function deeper{n}
  Dim a.l(n)
  Dim List li.l(n+1)
  For i=0 To n
    a(i)=n-i
    If AddLast(li()) Then li()=n*10+i
  Next
  Sort a()
  t=0
  If n>0 Then t=deeper{n-1}
  For i=0 To n                          ; as they were before the call
    If a(i)<>i Then t+1000
  Next
  ResetList li()
  i=0
  While NextItem(li())
    If li()<>n*10+i Then t+1000
    i+1
  Wend
  Function Return t+i
End Function

; ----------------------------------- global, Shared and local in one call
!TestBatchInit
  Dim g.l(4)
  Dim gg.w(1,2)
  Dim List gl.rec(5)
  fv=9 : zoff=0
!EndTestBatchInit

Function sharedarrays{}
  SHARED g(),gg(),gl()
  Dim a.l(4)
  r=0
  If ListBase(g())<>&g(0) Then r+1
  If ListBase(gg())<>&gg(0,0) Then r+2
  If ListBase(a())<>&a(0) Then r+4
  If ListBase(a())-ListBase(g())<>&a(0)-&g(0) Then r+8
  If ListBase(g())-ListBase(a())<>&g(0)-&a(0) Then r+16
  Function Return r
End Function

Function sharedused{}
  SHARED g(),gg(),gl()
  For i=0 To 4 : g(i)=4-i : Next
  For i=0 To 2 : gg(0,i)=9-i : gg(1,i)=5-i : Next
  Sort g()
  Sort gg()
  r=0
  For i=0 To 4
    If g(i)<>i Then r+1
  Next
  p=&gg(0,0)
  For i=1 To 5
    If Peek.w(p+i+i)<Peek.w(p+i+i-2) Then r+10
  Next
  If AddItem(gl()) Then gl()\k=77
  If FirstItem(gl()) Then r+gl()\k*100
  Function Return r
End Function

Function filled{}                       ; a further argument of the other kind
  SHARED g(),fv
  Dim a.l(4)
  Dim b.l(1,2)
  lv=4
  FillArray a(),fv
  FillArray g(),lv
  FillArray b(),fv-lv
  r=0
  For i=0 To 4
    If a(i)<>9 Then r+1
    If g(i)<>4 Then r+10
  Next
  For i=0 To 2
    If b(0,i)<>5 OR b(1,i)<>5 Then r+100
  Next
  FillArray a()
  For i=0 To 4
    If a(i)<>0 Then r+1000
  Next
  Function Return r
End Function

Function sortedby{}
  SHARED gl(),zoff
  Dim List li.rec(5)
  lo=0
  ClearList gl()
  For i=1 To 3
    If AddLast(gl()) Then gl()\k=(i*2) MOD 5
    If AddLast(li()) Then li()\k=(i*3) MOD 5
  Next
  SortList li(),zoff
  SortList gl(),lo
  t=0
  ResetList li()
  While NextItem(li()) : t=t*10+li()\k : Wend   ; 134
  ResetList gl()
  While NextItem(gl()) : t=t*10+gl()\k : Wend   ; 124
  Function Return t
End Function

; -------------------------------------- the address as a pushed argument
Function inked{}                        ; the pixels of the list's two lines
  n=0
  For i=19 To 50
    For j=32 To 48
      If ReadPixel_(RastPort(0),i,j)<>0 Then n+1
    Next
  Next
  Function Return n
End Function

Function labels{}                       ; both lists drawn, the first replaced
  Dim List li.gnode(3)
  Dim List lj.gnode(3)
  For i=1 To 2
    If AddLast(li()) Then li()\typ=0,"HHHH"
    If AddLast(lj()) Then lj()\typ=0,"...."
  Next
  GTListView 0,1,10,20,120,60,"",0,li()
  AttachGTList 0,0
  VWait 5
  h=inked{}
  GTChangeList 0,1
  GTChangeList 0,1,lj()
  VWait 5
  d=inked{}
  r=0
  If h>100 Then r=1
  If d>4 AND d<h/2 Then r+2
  DetachGTList 0
  Free GTList 0
  Function Return r
End Function

!TestCase{address}
  !CheckEq{lineadr{5},0,"one_dimension"}
  !CheckEq{manydims{4},0,"more_dimensions"}
!EndTestCase

!TestCase{address_shared}
  !CheckEq{sharedarrays{},0,"shared_and_local"}
  !CheckEq{ListBase(g()),&g(0),"global"}
!EndTestCase

!TestCase{shared_only}                  ; right in the original too
  !CheckEq{sharedused{},7700,"shared"}
!EndTestCase

!TestCase{items}
  !CheckEq{addnext{4},1234,"added"}
!EndTestCase

!TestCase{list_commands}
  !CheckEq{moves{},21311232,"items"}
!EndTestCase

!TestCase{sort_up}
  !CheckEq{five{0},12345,"issue"}
!EndTestCase

!TestCase{sort_one}                     ; every element, to the end
  !CheckEq{inorder{9,2,3,1},0,"one_dimension"}
!EndTestCase

!TestCase{sort_two}
  !CheckEq{inorder{4,2,3,2},0,"two_dimensions"}
!EndTestCase

!TestCase{sort_three}
  !CheckEq{inorder{4,2,3,3},0,"three_dimensions"}
!EndTestCase

!TestCase{sort_strings}
  !CheckStrEq{words{0},"apple fig pear plum ","words"}
!EndTestCase

!TestCase{sort_down}
  SortDown
  r=five{0}
  SortUp
  !CheckEq{r,54321,"down"}
!EndTestCase

!TestCase{recursive}
  !CheckEq{deeper{4},15,"levels"}
!EndTestCase

!TestCase{mixed_fill}
  !CheckEq{filled{},0,"values"}
!EndTestCase

!TestCase{mixed_sortlist}
  !CheckEq{sortedby{},134124,"orders"}
!EndTestCase

!TestCase{pushed}
  WbToScreen 0
  Window 0,100,20,200,100,$1000,"",1,2
  !CheckEq{labels{},3,"drawn"}
  Free Window 0
!EndTestCase
