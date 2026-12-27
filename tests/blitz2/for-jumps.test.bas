; for-jumps (#1440) - labels in and around For loops.  The errors are in the
; data sources: a Goto that leaves a loop and enters another one, and an On Goto
; whose targets lie at different For depths.  The cases use a label inside a
; loop in every way that is no jump, and jump where it is allowed.
DEFTYPE .l

!TestCase{uses}                        ; Restore, ?label and Gosub, both ways
  t=0
  Restore us_dat
  Read a
  Gosub us_sub
  p=?us_dat
  For i=1 To 3
    Goto us_over
.us_sub
    t+10
    Return
.us_dat
    Data 7,8
.us_over
    t+1
    If i=2
      Restore us_dat
      Read b
      q=?us_dat
      Gosub us_sub
    EndIf
  Next
  Restore us_dat
  Read c,d
  !CheckEq{t,23,"passes"}
  !CheckEq{a*1000+b*100+c*10+d,7778,"data"}
  !CheckEq{p-q,0,"address"}
!EndTestCase

!TestCase{to_the_for}                  ; the statement For enters nothing
  t=0:n=0
.tf_again:For i=1 To 3
    t+1
    If t=2
      Pop For
      Goto tf_again
    EndIf
  Next
  For j=1 To 2
    n+1
    If n=1
      Pop For
      Goto tf_for
    EndIf
  Next
.tf_for:For k=1 To 4
    n+10
  Next
  !CheckEq{t,5,"back"}
  !CheckEq{n,41,"forward"}
!EndTestCase

!TestCase{on_goto}                     ; targets at one depth, outside and inside
  t=0
  For i=1 To 3
    On i Goto og_a,og_b
    t+100
    Goto og_next
.og_a
    t+1
    Goto og_next
.og_b
    t+10
.og_next
  Next
  For i=1 To 3
    If i=2
      Pop For
      On i-1 Goto og_c,og_d
    EndIf
  Next
.og_d
  t+5000
.og_c
  !CheckEq{t,111,"branches"}
  !CheckEq{i,2,"counter"}
!EndTestCase
