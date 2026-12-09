; expr-bitops-float-dest (#1299) - BitTst of a whole variable under a Float
; destination gives -1.0 for a set bit.  The port gave the node the type of
; the operation instead of the handler's Word: rf.f=al BitTst 2 was 65535.0,
; with a Quick bit number 0.0.  The original refuses a bit operator under a
; Float destination ("Illegal Operator for Type"); the port compiles whole
; operands there (docs/blitz2/expression-types.md, "Bit operators"), so
; the test runs in the port only.
; Correct: -1.0, the value under a Word destination converted.

!TestCase{tst_float_destination}
  a.w=4 : qk.q=2 : al.l=4
  rf.f=al BitTst 2
  !CheckFltNear{rf,-1,0.0001,"l_const"}
  rf=a BitTst qk
  !CheckFltNear{rf,-1,0.0001,"w_q"}
  rf=al BitTst 1
  !CheckFltNear{rf,0,0.0001,"l_clear"}
!EndTestCase
