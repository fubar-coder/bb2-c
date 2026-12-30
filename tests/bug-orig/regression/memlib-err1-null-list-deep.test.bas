; memlib-err1-null-list-deep - "Out of Memory!" 12 procedure levels deep,
; taken by a SetErr handler: memlib's err1 frees nothing then (#1472), and the
; release of seterrlib in front of the handler frees the 13 local lists with
; their strings (14 list headers in two buckets with the global one).  The
; global list stays, so later allocations have a list (#1071, bug-orig test
; memlib-err1-null-list).  The program runs through inject: the AllocMem of
; the local array l (120000 bytes and memlib's 8) fails once; track reports
; what is left at the end.  The SetErr handler goes on at the label caught;
; there the array b is allocated and address 4 is compared with ExecBase,
; then a local array 12 levels deep again.
; Correct: in the handler as much memory is free as before the call (which
; follows one of the same depth, for the empty bucket memlib keeps), address 4
; still holds ExecBase, the program goes on, and nothing stays allocated
; (inject's report, asserted on `inject`).  (The original halts the CPU after
; the allocation fails.)

DEFTYPE .l

Statement deep{d,k}
  u$=String$("u",200)
  If d>0
    deep{d-1,k}
  Else
    Dim l.l(k)
  EndIf
End Statement

Statement deep2{d,p}
  If d>0
    deep2{d-1,p}
  Else
    Dim m.l(10)
    m(2)=5
    Poke.l p,m(2)
  EndIf
End Statement

!TestCase{out_of_memory_deep}
  Dim res.l(1)
  e=Peek.l(4)
  n=0
  deep{12,1}
  a=AvailMem_(0)
  SetErr
    f=AvailMem_(0)
    n=n+1
    Goto caught
  End SetErr
  If n=0
    deep{12,30000}
    !Check{0,"allocation_failed"}
    End
  EndIf
.caught
  !CheckEq{a-f,0,"local_memory"}
  Dim b.l(10)
  c=Peek.l(4)
  If c<>e Then Poke.l 4,e
  !CheckEq{c,e,"execbase_kept"}
  b(3)=7
  !CheckEq{b(3),7,"array_b"}
  deep2{12,&res(0)}
  !CheckEq{res(0),5,"array_m"}
!EndTestCase
