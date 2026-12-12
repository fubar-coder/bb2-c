; libfile-resized - a longer blitz2:acidlibs copied over the one loaded at
; the start (#1368, change acidlibs-on-demand): the compile of the driver
; (job changed) stops with "Library file changed: blitz2:acidlibs" (its
; size differs); RELOAD ALL LIBS (menu item 8, job reload) loads the new
; file, and the next compile (job again) compiles. The new file is the old
; one with eight zero bytes behind it (libfile-resized.test/pad8.spec): a
; length 0 ends the list of libraries, so it holds the same libraries. The
; command lines are tedstub's cli= steps between the jobs
; (libfile-resized.test.toml).
; Correct: changed "Library file changed: blitz2:acidlibs", again ok.
!TestCase{resized}
  !CheckEq{1,1,"driver"}
!EndTestCase
