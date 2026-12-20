; runerrs-off (#1438) - compiled without runtime error checking, RunErrsOff
; and RunErrsOn have no effect: the executable of a source with them
; (with.bas) is that of the source without them (without.bas).  other.bas
; differs in one constant: the comparison sees it.
DEFTYPE .l

Function.l load{f$}                   ; the file's bytes, its size in front
  m.l=0
  If ReadFile(0,f$)
    z.l=Lof(0)
    m=AllocMem(z+4,1)
    Poke.l m,z
    ReadMem 0,m+4,z
    CloseFile 0
  EndIf
  Function Return m
End Function

Function.l differs{a.l,b.l}           ; the number of different bytes, -1: the size
  d.l=0
  z.l=Peek.l(a)
  If Peek.l(b)<>z Then Function Return -1
  For i.l=4 To z+3
    If Peek.b(a+i)<>Peek.b(b+i) Then d+1
  Next
  Function Return d
End Function

!TestCase{identical}
  a=load{"@TESTDIR@/with"}
  b=load{"@TESTDIR@/without"}
  c=load{"@TESTDIR@/other"}
  !Require{a<>0 AND b<>0 AND c<>0,"loaded"}
  !Check{Peek.l(a)>500,"size"}
  !CheckEq{differs{a,b},0,"same"}
  !CheckEq{differs{b,c},1,"other"}
!EndTestCase
