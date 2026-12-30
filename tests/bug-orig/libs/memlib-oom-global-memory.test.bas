; memlib-oom-global-memory (#1472) - "Out of Memory!" that a SetErr handler
; takes: the program goes on, so its global strings and arrays must stay
; allocated.
; Correct: in the handler as much memory is free as before the call, and the
; global memory does not lie in one of exec's free chunks.
; Original: memlib frees all memory of the program before it raises the
; error.  The variables point into free memory, which the next allocation of
; any program overwrites.
DEFTYPE .l
Statement og_deep{n,k,s$}             ; the allocation k fails n calls deep
  u$=s$
  If n>0
    og_deep{n-1,k,u$}
  Else
    If k=1 Then Dim l.l(20000,20000)
    If k=2 Then InitBank 0,$70000000,0
  EndIf
End Statement
; while og_fail is set, the next AllocMem of a list header fails: 8 bytes in
; the original, 68 (eight headers) in the port
.og_task
  Dc.l 0
.og_old
  Dc.l 0
.og_fail
  Dc.l 0
Function$ og_text{}
  u$="text"
  InitBank 0,$70000000,0
  Function Return u$
End Function
Macro begin
  g$=String$("g",3000):w=0:b=0
  Dim gl.l(500)
  gl(500)=1234
  gsp=&g$:gap=&gl(0)
  x=AllocMem_($70000000,0)            ; a failure makes exec free its caches
  og_deep{0,0,g$}
End Macro
Macro handler                         ; !handler{label}: goes on at label
  a=AvailMem_(0)
  SetErr
    b=AvailMem_(0)
    Gosub og_scan
    Goto `1
  End SetErr
End Macro

!TestCase{local_memory}               ; localloc
  Goto lo_go
; gsf, gaf -1: the string, the array lies in a free chunk of exec (MemList);
; no procedure, since a call of one needs memlib
.og_scan
  gsf=0:gaf=0
  h=Peek.l(Peek.l(4)+322)
  While Peek.l(h)
    c=Peek.l(h+16)
    While c
      q=c+Peek.l(c+4)
      If gsp>=c AND gsp<q Then gsf=-1
      If gap>=c AND gap<q Then gaf=-1
      c=Peek.l(c)
    Wend
    h=Peek.l(h)
  Wend
  Return
.lo_go
  !begin
  !handler{og_local}
  og_deep{5,1,"x"}
  w=1
.og_local
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"memory"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase

!TestCase{global_memory}              ; globalloc
  !begin
  !handler{og_global}
  og_deep{5,2,"x"}
  w=1
.og_global
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"memory"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase

!TestCase{string_work_area}           ; globalloc in a string expression
  !begin
  a$="":k=Len("x"+Str$(41)):PutReg a3,p
  gsp=p                               ; the work area in place of g$
  !handler{og_work}
  a$="abc"+og_text{}
  w=1
.og_work
  ClrErr
  k=Len("x"+Str$(41)):PutReg a3,q
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"memory"}
  !CheckEq{gsf,0,"work_area_free"}
  !CheckEq{gaf,0,"global_array_free"}
  !CheckEq{q-p,0,"base"}
  a$="abc"+Str$(12)+g$
  !CheckEq{Len(a$),3000+Len("abc"+Str$(12)),"next_string"}
!EndTestCase

!TestCase{procedure_entry}            ; newmem
  Goto pe_go
.og_alloc
  TST.l og_fail
  BEQ og_alloc2
  MOVE.l a0,-(a7)
  MOVEA.l 276(a6),a0
  CMPA.l og_task,a0
  MOVEA.l (a7)+,a0                    ; keeps the CCR
  BNE og_alloc2
  CMPI.l #8,d0
  BEQ og_alloc1
  CMPI.l #68,d0
  BNE og_alloc2
.og_alloc1
  CLR.l og_fail
  MOVEQ #0,d0
  RTS
.og_alloc2
  MOVE.l og_old,-(a7)
  RTS
.pe_go
  !begin
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVE.l 276(a6),og_task
  CLR.l og_fail
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l #og_alloc,d0
  JSR -420(a6)                        ; SetFunction
  MOVE.l d0,og_old
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
  !handler{og_entry}
  MOVEQ #1,d0:MOVE.l d0,og_fail
  og_deep{20,0,""}                    ; an empty string takes 1 byte; behind the
                                      ; bucket the port keeps from other cases
  w=1
.og_entry
  ClrErr
  MOVEM.l d0-d1/a0-a1/a6,-(a7)
  MOVEA.l 4,a6
  MOVEA.l a6,a1
  MOVEA.w #-198,a0
  MOVE.l og_old,d0
  JSR -420(a6)
  MOVEM.l (a7)+,d0-d1/a0-a1/a6
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"memory"}
  !CheckEq{gsf,0,"global_string_free"}
  !CheckEq{gaf,0,"global_array_free"}
  og_deep{12,0,"x"}
  !CheckEq{gl(500),1234,"global_array"}
  !CheckEq{Peek.b(&g$+2999),103,"global_string"}
!EndTestCase
