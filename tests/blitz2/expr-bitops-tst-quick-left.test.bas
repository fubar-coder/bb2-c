; expr-bitops-tst-quick-left (#1304) - BitTst of a Quick left operand under
; a Word destination: rw.w=q BitTst 2 with q.q=5 was 0 for a constant bit
; number and for a Byte or Word bit number (-1 for a Long one).  A defect
; of the port (the node took the operation's Quick type instead of the
; handler's Word, as #1299), not of the original.
; Correct: -1 for each bit number, the values of blitz2 1.95.

!TestCase{tst_quick_left}
  q.q=5 : kb.b=2 : kw.w=2 : kl.l=2
  rw.w=q BitTst 2
  !CheckEq{rw,-1,"const"}
  rw=q BitTst kb
  !CheckEq{rw,-1,"byte"}
  rw=q BitTst kw
  !CheckEq{rw,-1,"word"}
  rw=q BitTst kl
  !CheckEq{rw,-1,"long"}
!EndTestCase
