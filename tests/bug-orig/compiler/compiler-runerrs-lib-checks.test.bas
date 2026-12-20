; compiler-runerrs-lib-checks (#1446) - a library whose first command in the
; source stands between RunErrsOff and RunErrsOn is linked without its error
; check area (uselib3a, asmlibs.c: debugga decides at the first use); a
; command of it in a checked section calls its check there, behind the
; library's code, in whatever was linked next.  Here bitmaplib: BitMap has
; the check of size and depth in the libraries of the CD and of the port.
; Correct: both BitMaps are made and the case runs to its end.

!TestCase{first_unchecked}
  RunErrsOff
  BitMap 0,320,16,1
  RunErrsOn
  BitMap 1,320,16,1
  !Check{-1,"reached"}
!EndTestCase
