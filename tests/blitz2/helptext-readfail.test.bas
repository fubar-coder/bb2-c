; helptext-readfail - a read of blitz2:acidlibs that fails while the help
; text of a library token is read from it (#1368, change
; acidlibs-on-demand): the compiler runs through inject, whose readfail
; makes the first Read on the third open of the file fail (the first two
; are the load at the start and the compile of the driver), the read of
; the header in the help= step of tedstub (unread): there is no help text,
; and the editor shows the name alone.
; Correct: unread "none"; the driver compiles.
!TestCase{readfail}
  !CheckEq{1,1,"driver"}
!EndTestCase
