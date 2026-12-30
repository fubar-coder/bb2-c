; compiler-seterr-string-base (#1470) - the string work area after an error
; that left a Function called while a statement was building a string.  The
; caller moves the base of the area (the library variable of strings1lib)
; behind its unfinished string for the call; the handler gets the start of
; the area back.
; Correct: a string expression leaves A3 at the same place before the
; error and in the handler, D0 holds the message at the handler's first
; statement.
; Original: the base stays behind the unfinished string, and every further
; error adds its part.  (left_side: the port moves the base in one more
; place, #1213; the original gives the correct result there.)
DEFTYPE .l
.ss_boom
  Dc.b "Boom",0
  Even
Function$ ss_text{n.l}
  If n Then MOVE.l #ss_boom,d0:TRAP #0
  Function Return "ok"
End Function
Function$ ss_outer{n.l}
  Function Return "de"+ss_text{n}
End Function
Function ss_num{n.l}
  If n Then MOVE.l #ss_boom,d0:TRAP #0
  Function Return 7
End Function
Macro begin                           ; the probe: where a string starts
  a$="":msg=0:n=0:w=0
  k=Len("x"+Str$(41)):PutReg a3,p
End Macro
Macro handler                         ; !handler{label}: goes on at label
  SetErr
    PutReg d0,msg
    PutReg a3,h
    k=Len("x"+Str$(41)):PutReg a3,q
    Goto `1
  End SetErr
End Macro

!TestCase{prefix}
  !begin
  !handler{sb_prefix}
  a$="abc"+ss_text{1}
  w=1
.sb_prefix
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{prefix_long}
  !begin
  !handler{sb_prefix_long}
  a$="abcdef"+ss_text{1}
  w=1
.sb_prefix_long
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{no_prefix}
  !begin
  !handler{sb_no_prefix}
  a$=ss_text{1}
  w=1
.sb_no_prefix
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{nested}                 ; two Functions left
  !begin
  !handler{sb_nested}
  a$="abc"+ss_outer{1}
  w=1
.sb_nested
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{numeric}
  !begin
  !handler{sb_numeric}
  a$="abc"+Str$(ss_num{1})
  w=1
.sb_numeric
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{left_side}
  !begin
  Dim ls$(3)
  b$="z"
  !handler{sb_left_side}
  ls$(Len(ss_text{1}))="abcd"+b$
  w=1
.sb_left_side
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
!EndTestCase

!TestCase{repeated}                   ; ten errors, one after the other
  !begin
  !handler{sb_again}
.sb_again
  n+1
  If n<=10 Then a$="abc"+ss_text{1}
  ClrErr
  !CheckEq{n,11,"errors"}
  !CheckEq{w,0,"abandoned"}
  !CheckEq{q-p,0,"base"}
!EndTestCase
