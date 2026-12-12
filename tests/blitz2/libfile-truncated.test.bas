; libfile-truncated - blitz2:acidlibs cut short after the start (#1368,
; change acidlibs-on-demand): the compile of the driver (job changed) stops
; with "Library file changed: blitz2:acidlibs" (its size differs). The
; program libfile-truncated.test/cut writes the file without its last 4096
; bytes to RAM:, Copy puts it over the file; both are tedstub's cli= steps
; between the jobs (libfile-truncated.test.toml).
; Correct: changed "Library file changed: blitz2:acidlibs".
!TestCase{truncated}
  !CheckEq{1,1,"driver"}
!EndTestCase
