; libfile-readfail - a read of blitz2:acidlibs that fails during a compile
; (#1368, change acidlibs-on-demand): blitz2 reads a library's code from the
; file when the compile uses it, through a handle it opens at the first
; read of the compile. The compiler runs through inject, whose readfail
; makes the first Read on the second open of the file fail (the first is
; the load at the start), the first read of the driver's compile, so the
; compile stops with "Library file not readable: blitz2:acidlibs" and the
; case does not run.
; Correct: the driver's compile "Library file not readable: blitz2:acidlibs".
!TestCase{readfail}
  !CheckEq{1,1,"driver"}
!EndTestCase
