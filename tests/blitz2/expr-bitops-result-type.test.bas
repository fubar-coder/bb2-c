; expr-bitops-result-type (#1299) - the result type of the bit operators.
; BitTst gives a Word (-1 for a set bit, 0 for a clear one), BitSet, BitClr
; and BitChg a Long, of operands of every type (blitz2.s:9583, :9590).  The
; port gave the node the type of the operation instead (a defect of the
; port, not of the original): under a Long destination rl.l=a BitTst 2 was
; 65535, with a Quick bit number under a Word or Quick destination 0, a
; BitTst in a comparison, a Long sum or as a Long parameter 65535, BitSet
; of a Quick under a Word destination and in a comparison a Quick.  The
; folded form was right.
; Correct: the values of the checks, those of blitz2 1.95.  The Float
; destination, which the original refuses, is expr-bitops-float-dest.

Function.l lpar{x.l}
  Function Return x
End Function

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

!TestCase{tst_quick_destination}
  a.w=4 : qk.q=2 : q.q=5
  rq.q=a BitTst qk
  !CheckQEq{rq,-1,"w_q"}
  rq=q BitTst 2
  !CheckQEq{rq,-1,"q_const"}
!EndTestCase

!TestCase{tst_comparison}
  a.w=4 : al.l=4 : kl.l=2 : q.q=5
  rw.w=0
  If (al BitTst 2)=-1 Then rw=1
  !CheckEq{rw,1,"l_const"}
  rw=0
  If (a BitTst kl)=-1 Then rw=1
  !CheckEq{rw,1,"w_l"}
  rw=0
  If (q BitTst 2)=-1 Then rw=1
  !CheckEq{rw,1,"q_const"}
!EndTestCase

!TestCase{tst_long_sum_parameter}
  a.w=4 : zl.l=0
  rl.l=zl+(a BitTst 2)
  !CheckEq{rl,-1,"sum"}
  rl=lpar{a BitTst 2}
  !CheckEq{rl,-1,"parameter"}
!EndTestCase

!TestCase{bitset_word_destination}
  a.w=4 : qk.q=1 : q.q=4
  rw.w=a BitSet qk
  !CheckEq{rw,6,"set_w_q"}
  rw=q BitSet 1
  !CheckEq{rw,6,"set_q_const"}
  rw=a BitChg qk
  !CheckEq{rw,6,"chg_w_q"}
  rw=q BitChg 1
  !CheckEq{rw,6,"chg_q_const"}
!EndTestCase

!TestCase{bitset_quick_destination}
  q.q=4
  rq.q=q BitSet 1
  !CheckQEq{rq,6,"set_q_const"}
!EndTestCase

!TestCase{bitset_comparison}
  a.w=4 : q.q=4
  rw.w=0
  If (q BitSet 1)=6 Then rw=1
  !CheckEq{rw,1,"set_q_const"}
  rw=0
  If (a BitSet 20)=1048580 Then rw=1
  !CheckEq{rw,1,"set_w_20"}
!EndTestCase
