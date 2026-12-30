; errtraplib-seterr-local-memory (#1471) - the local memory of the
; procedures an error has left, when a SetErr handler takes the error.
; Correct: at the first statement of the handler, and behind it, as much
; memory is free as before the call, D0 holds the message, and global
; strings and arrays are as before.
; Original: the local strings and arrays stay allocated until the program
; ends, and those of every further error with them.
DEFTYPE .l
.lm_boom
  Dc.b "Boom",0
  Even
Statement lm_calls{n,e,s$}            ; n calls deep, each with two strings
  u$=s$+"x"
  v$=String$("v",500)
  If n>0
    lm_calls{n-1,e,u$}
  Else
    If e Then MOVE.l #lm_boom,d0:TRAP #0
  EndIf
End Statement
Function$ lm_text{e}
  u$=String$("u",2000)
  If e Then MOVE.l #lm_boom,d0:TRAP #0
  Function Return Left$(u$,2)
End Function
Statement lm_array{e}
  Dim l.l(1000)
  l(1000)=1
  If e Then MOVE.l #lm_boom,d0:TRAP #0
End Statement
Macro begin                           ; the global memory
  g$="global":a$="abcuu":w=0:msg=0:n=0
  Dim gl.l(10)
  gl(10)=1234
End Macro
Macro handler                         ; !handler{label}: goes on at label
  a=AvailMem_(0)
  SetErr
    PutReg d0,msg
    b=AvailMem_(0)
    Goto `1
  End SetErr
End Macro

!TestCase{one_call}
  !begin
  lm_calls{0,0,g$}
  !handler{lm_one}
  lm_calls{0,1,g$}
  w=1
.lm_one
  ClrErr
  lm_calls{0,0,g$}
  c=AvailMem_(0)
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckStrEq{g$,"global","global_string"}
  !CheckEq{gl(10),1234,"global_array"}
  !CheckEq{a-c,0,"next_call"}
!EndTestCase

!TestCase{recursion}                  ; 11 calls, more than a bucket of memlib
  !begin
  lm_calls{10,0,g$}
  !handler{lm_rec}
  lm_calls{10,1,g$}
  w=1
.lm_rec
  ClrErr
  lm_calls{10,0,g$}
  c=AvailMem_(0)
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckStrEq{g$,"global","global_string"}
  !CheckEq{gl(10),1234,"global_array"}
  !CheckEq{a-c,0,"next_call"}
!EndTestCase

!TestCase{string_expression}          ; a Function, the string unfinished
  !begin
  a$="abc"+lm_text{0}
  !handler{lm_exp}
  a$="abc"+lm_text{1}
  w=1
.lm_exp
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckStrEq{g$,"global","global_string"}
  !CheckEq{gl(10),1234,"global_array"}
  !CheckStrEq{a$,"abcuu","not_assigned"}
!EndTestCase

!TestCase{local_array}
  !begin
  lm_array{0}
  !handler{lm_arr}
  lm_array{1}
  w=1
.lm_arr
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckStrEq{g$,"global","global_string"}
  !CheckEq{gl(10),1234,"global_array"}
!EndTestCase

!TestCase{repeated}                   ; 100 errors
  !begin
  lm_calls{10,0,g$}
  !handler{lm_again}
.lm_again
  n+1
  If n<=100 Then lm_calls{10,1,g$}
  ClrErr
  !CheckEq{w,0,"abandoned"}
  !CheckEq{a-b,0,"handler"}
  !CheckStrEq{Peek$(msg),"Boom","message"}
  !CheckStrEq{g$,"global","global_string"}
  !CheckEq{gl(10),1234,"global_array"}
  !CheckEq{n,101,"errors"}
!EndTestCase
