; probe
DEFTYPE .l

!TestCase{blitz_unchecked}            ; the mode the checks look at
  RunErrsOff
  BLITZ
  RunErrsOn
  Mouse On
  mx=MouseX
  AMIGA
  !Check{-1,"reached"}
!EndTestCase
