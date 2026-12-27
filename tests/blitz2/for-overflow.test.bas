; for-overflow (#1440) - overflow checking and the constants of a For loop: an
; end value or a step that does not fit the counter's type is the runtime error
; "OverFlow Error" at the For, as with a variable; one that fits is none.  An
; error ends the program: one case each.
DEFTYPE .l

!TestCase{constants_fit}
  t=0
  For b.b=125 To 126:t+1:Next
  For b=-124 To -126 Step -2:t+1:Next
  For w.w=31000 To 31600 Step 300:t+1:Next
  For i=1 To 70000 Step 35000:t+1:Next
  For q.q=0 To 2 Step 0.5:t+1:Next
  For f.f=1 To 3:t+1:Next
  !CheckEq{t,17,"passes"}
!EndTestCase

!TestCase{byte_end}
  !ExpectError{"OverFlow Error"}
  For b.b=1 To 300:Next
!EndTestCase

!TestCase{byte_step}
  !ExpectError{"OverFlow Error"}
  For b.b=1 To 100 Step 200:Next
!EndTestCase

!TestCase{byte_end_long}
  !ExpectError{"OverFlow Error"}
  For b.b=1 To 70000:Next
!EndTestCase

!TestCase{word_end}
  !ExpectError{"OverFlow Error"}
  For w.w=1 To 40000:Pop For:Goto we_out:Next
.we_out
!EndTestCase

!TestCase{word_step}
  !ExpectError{"OverFlow Error"}
  For w.w=1 To 100 Step 65537:Next
!EndTestCase

!TestCase{variable_end}
  n=300
  !ExpectError{"OverFlow Error"}
  For b.b=1 To n:Next
!EndTestCase

!TestCase{unchecked_section}           ; no check: the low bits
  t=0
  RunErrsOff
  For b.b=1 To 260:t+1:Next
  RunErrsOn
  !CheckEq{t,4,"passes"}
!EndTestCase
