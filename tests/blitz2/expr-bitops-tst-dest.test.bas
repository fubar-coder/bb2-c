; expr-bitops-tst-dest - BitTst of a variable gives -1 for a set bit and 0
; for a clear one under every destination (#1299, a defect of the port: under
; a Long destination 65535, with a Quick bit number under a Word destination
; 0).  The original gives -1.  The folded form is right in the port.
; Correct: the values of the checks.

!TestCase{long_destination}
  a.w=4 : k.w=2 : qk.q=2 : al.l=4
  rl.l=4 BitTst 2
  !CheckEq{rl,-1,"const"}
  rl=a BitTst 2
  !CheckEq{rl,-1,"w_const"}
  rl=a BitTst k
  !CheckEq{rl,-1,"w_w"}
  rl=a BitTst qk
  !CheckEq{rl,-1,"w_q"}
  rl=al BitTst 2
  !CheckEq{rl,-1,"l_const"}
  rl=al BitTst 1
  !CheckEq{rl,0,"l_clear"}
!EndTestCase

!TestCase{word_destination_quick_bit}
  a.w=4 : qk.q=2
  rw.w=a BitTst qk
  !CheckEq{rw,-1,"w_q"}
!EndTestCase
