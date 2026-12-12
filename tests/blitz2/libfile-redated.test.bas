; libfile-redated - the date of blitz2:acidlibs set after the start (#1368,
; change acidlibs-on-demand): the compile of the driver (job changed) stops
; with "Library file changed: blitz2:acidlibs" (its date differs, its size
; does not); RELOAD ALL LIBS (menu item 8, job reload) loads the file again
; with its date, and the next compile (job again) compiles. The command
; line is tedstub's cli= step between the jobs (libfile-redated.test.toml).
; Correct: changed "Library file changed: blitz2:acidlibs", again ok.
!TestCase{redated}
  !CheckEq{1,1,"driver"}
!EndTestCase
