; probe
DEFTYPE .l

!TestCase{amiga_unchecked}
  BLITZ
  RunErrsOff
  AMIGA
  RunErrsOn
  BitMap 0,320,16,1
  !Check{-1,"reached"}
!EndTestCase
