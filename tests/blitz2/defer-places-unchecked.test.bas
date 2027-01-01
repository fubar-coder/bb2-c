; defer-places-unchecked (OpenSpec change defer-block-heads, #1477) - a For
; left by On..Goto without Pop For, and a block with a Defer beside it in the same
; subroutine.  When the first runs is left open: checked is only that each
; statement runs once and not at the jump.  Correct: the checks.  t$ is the
; way through a case.  Only without runtime error checking (see the .toml).
DEFTYPE .l
Statement dq_run{a$}
  Shared t$
  t$=t$+a$
End Statement
Function.l dq_count{c$}
  Shared t$
  n=0
  For k=1 To Len(t$)
    If Mid$(t$,k,1)=c$ Then n+1
  Next
  Function Return n
End Function

!TestCase{for_beside}
  t$=""
  Gosub fb_sub
  !CheckStrEq{Left$(t$,1),".","jump"}
  !CheckEq{dq_count{"1"},1,"first"}
  !CheckEq{dq_count{"2"},1,"second"}
  !CheckEq{Len(t$),4,"length"}
  Goto fb_on
.fb_sub
  For i=1 To 3
    Defer dq_run{"1"}
    On i Goto fb_out
  Next
.fb_out
  t$=t$+"."
  If 1
    Defer dq_run{"2"}
    t$=t$+"a"
  EndIf
  Return
.fb_on
!EndTestCase
