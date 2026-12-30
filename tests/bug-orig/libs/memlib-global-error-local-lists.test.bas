; memlib-global-error-local-lists (#1473) - a global allocation or free that
; fails in a procedure, the error taken by a SetErr handler: the local
; memory of the procedures it has left.  The program runs through inject
; (track: what the process leaves allocated).
; Correct: the memory is free in the handler, and nothing is left at the end.
; Original: memlib has the global list as the current one when it raises the
; error, and never gets the local lists back: their memory stays allocated
; after the end of the program.
DEFTYPE .l
Statement hl_deep{n,k,s$}
  u$=s$+"x"
  If n>0
    hl_deep{n-1,k,u$}
  Else
    If k=1 Then InitBank 0,$70000000,0
    If k=2 Then LEA $1008,a1:TokeJsr $c003 ; globfree, no block of memlib
  EndIf
End Statement
Macro handler                         ; !handler{label}: goes on at label
  w=0
  hl_deep{5,0,"x"}
  x=AllocMem_($70000000,0)            ; a failure makes exec free its caches
  a=AvailMem_(0)
  SetErr
    b=AvailMem_(0)
    Goto `1
  End SetErr
End Macro

!TestCase{global_alloc}
  !handler{hl_alloc}
  hl_deep{5,1,"x"}
  w=1
.hl_alloc
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
!EndTestCase

!TestCase{global_free}
  !handler{hl_free}
  hl_deep{5,2,"x"}
  w=1
.hl_free
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
!EndTestCase
