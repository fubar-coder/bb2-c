; runerrs-modes (#1438) - BLITZ and AMIGA behind RunErrsOff: the checks of
; the commands for one mode, further down, know the mode the program is in.
DEFTYPE .l

!TestCase{blitz_unchecked}            ; Mouse On: only in Blitz mode
  RunErrsOff
  BLITZ
  RunErrsOn
  Mouse On
  AMIGA
  !Check{-1,"reached"}
!EndTestCase

!TestCase{amiga_unchecked}            ; Screen: only in Amiga mode
  BLITZ
  RunErrsOff
  AMIGA
  RunErrsOn
  Screen 0,3
  CloseScreen 0
  !Check{-1,"reached"}
!EndTestCase

!TestCase{qamiga_unchecked}
  BLITZ
  RunErrsOff
  QAMIGA
  RunErrsOn
  Screen 0,3
  CloseScreen 0
  BLITZ
  AMIGA
  !Check{-1,"reached"}
!EndTestCase
