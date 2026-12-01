; proc-string-endfunction-cvi (#1240) - Cvi of a string Function left
; through End Function reads the empty string: 0.  The original's End
; Function writes no string, so Cvi reads the two bytes the string work
; area held before (the "ZZ" of d$, or the "01" of the string the
; Function's body built there).  Without runtime error checking: with it
; Cvi of the empty string is the runtime error "Cvi needs a String of at
; least 2 Characters".  The rest of the bug: proc-string-endfunction.
; Correct: every Cvi gives 0.
DEFTYPE .l
Function$ fn{}
End Function
Function$ fs{}
  zz$="0123456789"
End Function
Function$ fc{c}
  If c Then Function Return "a"
End Function
!TestCase{convert}
  d$=String$("Z",60) : v=Cvi(fn{})
  !CheckEq{v,0,"fn"}
  d$=String$("Z",60) : v=Cvi(fs{})
  !CheckEq{v,0,"body"}
  d$=String$("Z",60) : v=Cvi(fc{0})
  !CheckEq{v,0,"cond"}
!EndTestCase
