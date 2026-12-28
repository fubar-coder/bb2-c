; compiler-exit-flush-request (#1429) - at its end blitz2 asks for 256 MB
; (flushlibs) so that exec removes unused libraries.  While another program
; has a library or device loaded from disk, that can crash Kickstart 3.1:
; ramlib frees the segments of the library twice (alert 81000005).  The
; crash needs a hit in a very short window, so the request itself is
; tested: inject lets every allocation of 256 MB fail and counts them.
; Correct: blitz2 makes no such request.
!TestCase{no_request}
  !CheckEq{1,1,"hello"}
!EndTestCase
