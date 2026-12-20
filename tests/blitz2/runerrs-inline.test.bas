; runerrs-inline (#1438) - the directives in the middle of a line: the
; statements and labels around them do the same as without them.
!TestCase{inline}
  a=0
  a+1:RunErrsOff:a+2:RunErrsOn:a+4
  RunErrsOff:a+8:RunErrsOn
  Goto il_on
  a+1000
.il_on:RunErrsOff:a+16
.il_two:RunErrsOn:a+32:RunErrsOff:a+64
  If a=127 Then RunErrsOn:a+128
  RunErrsOn
  !CheckEq{a,255,"sum"}
!EndTestCase
