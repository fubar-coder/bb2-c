; proc-string-endfunction (#1240) - a string Function left through End
; Function, without reaching Function Return, returns the empty string, as
; Function Return "" does.  The original's End Function writes only the
; length 0, no string; the caller takes back one byte for the 0 behind the
; string of Function Return, so its string pointer ends one byte in front:
; in a concatenation the character before the call is overwritten
; ("abc"+fc{0}+"d" gives "abd" and a 0), the result's first bytes are
; what the string work area held before (Cvi reads them: the test
; proc-string-endfunction-cvi), and as the first string of a statement
; the 0 goes to the byte in front of the string work area (the case front
; puts a marker there and restores it afterwards: a program that writes
; there fails at its end).  The original's values are the declared
; deviations.
; Correct: every case gives the values of its checks.
DEFTYPE .l
Function$ fn{}
End Function
Function$ fs{}
  zz$="0123456789"
End Function
Function$ fc{c}
  If c Then Function Return "a"
End Function
!TestCase{concat}
  d$=String$("Z",60) : q$="abc"+fn{}+"d"
  !CheckEq{Len(q$),4,"len"}
  !CheckStrEq{q$,"abcd","fn"}
  d$=String$("Z",60) : q$="abc"+fs{}+"d"
  !CheckStrEq{q$,"abcd","body"}
!EndTestCase
!TestCase{cond}
  d$=String$("Z",60) : q$="abc"+fc{0}+"d"
  !CheckStrEq{q$,"abcd","none"}
  d$=String$("Z",60) : q$="abc"+fc{1}+"d"
  !CheckStrEq{q$,"abcad","returned"}
!EndTestCase
!TestCase{alone}
  d$=String$("Z",60) : q$=fn{}
  !CheckEq{Len(q$),0,"len"}
  !CheckStrEq{q$,"","value"}
  d$=String$("Z",60) : !CheckEq{Len(fn{}),0,"len_direct"}
  d$=String$("Z",60) : q$=fc{0}
  !CheckEq{Len(q$),0,"cond_len"}
!EndTestCase
!TestCase{front}
  ; the byte in front of the string work area (the string base at
  ; -32760(a5)): a marker there, then a statement whose first string is
  ; the Function's
  MOVE.l -32760(a5),d0 : PutReg d0,b
  m.b=Peek.b(b-1) : Poke.b b-1,$5A
  d$=String$("Z",60) : v=Val(fn{})
  p.b=Peek.b(b-1) : Poke.b b-1,$5A
  d$=String$("Z",60) : q$=fn{}+"xy"
  r.b=Peek.b(b-1) : Poke.b b-1,m
  !CheckEq{p,$5A,"kept"}
  !CheckStrEq{q$,"xy","first"}
  !CheckEq{r,$5A,"first_kept"}
!EndTestCase
