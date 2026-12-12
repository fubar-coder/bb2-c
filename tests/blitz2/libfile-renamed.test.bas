; libfile-renamed - blitz2:acidlibs renamed after the start (#1368, change
; acidlibs-on-demand): blitz2 reads a library's code from the file when a
; compile uses it, so the compile of the driver (job gone) stops with
; "Library file not found: blitz2:acidlibs"; renamed back, the next compile
; (job again) reads the file and compiles. The command lines are tedstub's
; cli= steps between the jobs (libfile-renamed.test.toml).
; Correct: gone "Library file not found: blitz2:acidlibs", again ok.
!TestCase{renamed}
  !CheckEq{1,1,"driver"}
!EndTestCase
