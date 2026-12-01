; proc-string-endfunction (#1240) - AB3 mode: a string Function left
; through End Function, without reaching Function Return, returns the
; empty string, as in BB2 mode (the fix is in the shared code; the tests
; of BB2 mode are tests/blitz2/proc-string-endfunction and its -cvi).
; AmiBlitz3 has the original's bug: in a concatenation the character
; before the call is overwritten ("abc"+fc{0}+"d" gives "abd" and a 0);
; its values are its deviations (docs/ab3/variant.md, row
; proc_endfunction_str).  No Cvi here: AmiBlitz3's Cvi reads two bytes of
; an empty string.
; Correct: every case gives the values of its checks.
DEFTYPE .l
Function$ fn{}
End Function
Function$ fc{c}
  If c Then Function Return "a"
End Function
!TestCase{endfunc_concat}
  d$=String$("Z",60) : q$="abc"+fn{}+"d"
  !CheckEq{Len(q$),4,"len"}
  !CheckStrEq{q$,"abcd","fn"}
  d$=String$("Z",60) : q$="abc"+fc{0}+"d"
  !CheckStrEq{q$,"abcd","none"}
  d$=String$("Z",60) : q$="abc"+fc{1}+"d"
  !CheckStrEq{q$,"abcad","returned"}
!EndTestCase
!TestCase{endfunc_alone}
  d$=String$("Z",60) : q$=fn{}
  !CheckEq{Len(q$),0,"len"}
  !CheckStrEq{q$,"","value"}
  d$=String$("Z",60) : q$=fc{0}
  !CheckEq{Len(q$),0,"cond_len"}
!EndTestCase
