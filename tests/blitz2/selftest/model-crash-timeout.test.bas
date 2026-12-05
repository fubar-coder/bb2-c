; model-crash-timeout: a division by zero without runtime error checking (the
; port's cell): the CPU's division trap stops the program in the system's
; requester "Software Failure"; the crash check of the emulator session
; sees it (vector 5).  The checks of the test model's crash state, ctest
; blitz2_selftest_model_crash*.
!TestCase{div0}
  vw.w=7 : zw.w=0
  rw.w=vw/zw
  !Check{0,"after"}
!EndTestCase
