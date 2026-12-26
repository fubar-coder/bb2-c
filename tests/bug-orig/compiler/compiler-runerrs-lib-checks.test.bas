; compiler-runerrs-lib-checks (#1446) - a library whose first command in the
; source stands between RunErrsOff and RunErrsOn was linked without its error
; check area (debugga at the first use decided); a command of it in a checked
; section called its check there, behind the library's code, in whatever was
; linked next.  A program compiled with runtime error checking has the area of
; every library; the checks are called in the checked sections.
; long_division: ldivlib (the C libraries check "Division by Zero", the CD's
; ldivlib has no check); no line before it may divide two Longs.
; first_unchecked: bitmaplib, BitMap has the check of size and depth in both
; libraries.

!TestCase{long_division}
  DEFTYPE .l
  a=100 : b=7
  RunErrsOff
  c=a/b
  RunErrsOn
  !CheckEq{c,14,"unchecked"}
  c=a/b
  !CheckEq{c,14,"checked"}
!EndTestCase

!TestCase{first_unchecked}
  RunErrsOff
  BitMap 0,320,16,1
  RunErrsOn
  BitMap 1,320,16,1
  !Check{-1,"reached"}
!EndTestCase
