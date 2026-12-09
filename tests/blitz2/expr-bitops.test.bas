; expr-bitops - BitTst, BitSet, BitClr and BitChg with variables, their
; result types, their bit numbers beyond 31 and their precedence (#1295;
; docs/blitz2/expression-type-tables.md "BitTst" and "BitSet, BitClr, BitChg",
; docs/blitz2/expression-types.md).  The operand on the right is the number
; of the bit (taken modulo 32); BitTst gives a Word (-1 or 0), the others a
; Long; the operators bind more tightly than every other binary operator.
; Every value is checked in the constant form (the fold) and in the form
; with variables of every type, which must agree.
; Correct: the values of the checks.

!TestCase{bitset_variables}
  b.b=5 : w.w=5 : l.l=5 : q.q=5
  kb.b=1 : kw.w=1 : kl.l=1 : kq.q=1
  rl.l=5 BitSet 1
  !CheckEq{rl,7,"const_const"}
  rl=b BitSet 1
  !CheckEq{rl,7,"b_const"}
  rl=w BitSet 1
  !CheckEq{rl,7,"w_const"}
  rl=l BitSet 1
  !CheckEq{rl,7,"l_const"}
  rl=q BitSet 1
  !CheckEq{rl,7,"q_const"}
  rl=5 BitSet kb
  !CheckEq{rl,7,"const_b"}
  rl=5 BitSet kw
  !CheckEq{rl,7,"const_w"}
  rl=5 BitSet kl
  !CheckEq{rl,7,"const_l"}
  rl=5 BitSet kq
  !CheckEq{rl,7,"const_q"}
  rl=b BitSet kb
  !CheckEq{rl,7,"b_b"}
  rl=b BitSet kw
  !CheckEq{rl,7,"b_w"}
  rl=b BitSet kl
  !CheckEq{rl,7,"b_l"}
  rl=b BitSet kq
  !CheckEq{rl,7,"b_q"}
  rl=w BitSet kb
  !CheckEq{rl,7,"w_b"}
  rl=w BitSet kw
  !CheckEq{rl,7,"w_w"}
  rl=w BitSet kl
  !CheckEq{rl,7,"w_l"}
  rl=w BitSet kq
  !CheckEq{rl,7,"w_q"}
  rl=l BitSet kb
  !CheckEq{rl,7,"l_b"}
  rl=l BitSet kw
  !CheckEq{rl,7,"l_w"}
  rl=l BitSet kl
  !CheckEq{rl,7,"l_l"}
  rl=l BitSet kq
  !CheckEq{rl,7,"l_q"}
  rl=q BitSet kb
  !CheckEq{rl,7,"q_b"}
  rl=q BitSet kw
  !CheckEq{rl,7,"q_w"}
  rl=q BitSet kl
  !CheckEq{rl,7,"q_l"}
  rl=q BitSet kq
  !CheckEq{rl,7,"q_q"}
!EndTestCase

!TestCase{bitclr_variables}
  b.b=5 : w.w=5 : l.l=5 : q.q=5
  kb.b=0 : kw.w=0 : kl.l=0 : kq.q=0
  rl.l=5 BitClr 0
  !CheckEq{rl,4,"const_const"}
  rl=b BitClr 0
  !CheckEq{rl,4,"b_const"}
  rl=w BitClr 0
  !CheckEq{rl,4,"w_const"}
  rl=l BitClr 0
  !CheckEq{rl,4,"l_const"}
  rl=q BitClr 0
  !CheckEq{rl,4,"q_const"}
  rl=5 BitClr kb
  !CheckEq{rl,4,"const_b"}
  rl=5 BitClr kw
  !CheckEq{rl,4,"const_w"}
  rl=5 BitClr kl
  !CheckEq{rl,4,"const_l"}
  rl=5 BitClr kq
  !CheckEq{rl,4,"const_q"}
  rl=b BitClr kb
  !CheckEq{rl,4,"b_b"}
  rl=b BitClr kw
  !CheckEq{rl,4,"b_w"}
  rl=b BitClr kl
  !CheckEq{rl,4,"b_l"}
  rl=b BitClr kq
  !CheckEq{rl,4,"b_q"}
  rl=w BitClr kb
  !CheckEq{rl,4,"w_b"}
  rl=w BitClr kw
  !CheckEq{rl,4,"w_w"}
  rl=w BitClr kl
  !CheckEq{rl,4,"w_l"}
  rl=w BitClr kq
  !CheckEq{rl,4,"w_q"}
  rl=l BitClr kb
  !CheckEq{rl,4,"l_b"}
  rl=l BitClr kw
  !CheckEq{rl,4,"l_w"}
  rl=l BitClr kl
  !CheckEq{rl,4,"l_l"}
  rl=l BitClr kq
  !CheckEq{rl,4,"l_q"}
  rl=q BitClr kb
  !CheckEq{rl,4,"q_b"}
  rl=q BitClr kw
  !CheckEq{rl,4,"q_w"}
  rl=q BitClr kl
  !CheckEq{rl,4,"q_l"}
  rl=q BitClr kq
  !CheckEq{rl,4,"q_q"}
!EndTestCase

!TestCase{bitchg_variables}
  b.b=5 : w.w=5 : l.l=5 : q.q=5
  kb.b=2 : kw.w=2 : kl.l=2 : kq.q=2
  rl.l=5 BitChg 2
  !CheckEq{rl,1,"const_const"}
  rl=b BitChg 2
  !CheckEq{rl,1,"b_const"}
  rl=w BitChg 2
  !CheckEq{rl,1,"w_const"}
  rl=l BitChg 2
  !CheckEq{rl,1,"l_const"}
  rl=q BitChg 2
  !CheckEq{rl,1,"q_const"}
  rl=5 BitChg kb
  !CheckEq{rl,1,"const_b"}
  rl=5 BitChg kw
  !CheckEq{rl,1,"const_w"}
  rl=5 BitChg kl
  !CheckEq{rl,1,"const_l"}
  rl=5 BitChg kq
  !CheckEq{rl,1,"const_q"}
  rl=b BitChg kb
  !CheckEq{rl,1,"b_b"}
  rl=b BitChg kw
  !CheckEq{rl,1,"b_w"}
  rl=b BitChg kl
  !CheckEq{rl,1,"b_l"}
  rl=b BitChg kq
  !CheckEq{rl,1,"b_q"}
  rl=w BitChg kb
  !CheckEq{rl,1,"w_b"}
  rl=w BitChg kw
  !CheckEq{rl,1,"w_w"}
  rl=w BitChg kl
  !CheckEq{rl,1,"w_l"}
  rl=w BitChg kq
  !CheckEq{rl,1,"w_q"}
  rl=l BitChg kb
  !CheckEq{rl,1,"l_b"}
  rl=l BitChg kw
  !CheckEq{rl,1,"l_w"}
  rl=l BitChg kl
  !CheckEq{rl,1,"l_l"}
  rl=l BitChg kq
  !CheckEq{rl,1,"l_q"}
  rl=q BitChg kb
  !CheckEq{rl,1,"q_b"}
  rl=q BitChg kw
  !CheckEq{rl,1,"q_w"}
  rl=q BitChg kl
  !CheckEq{rl,1,"q_l"}
  rl=q BitChg kq
  !CheckEq{rl,1,"q_q"}
!EndTestCase

; BitTst under a Word destination, a set bit -1, a clear one 0
!TestCase{bittst_variables}
  b.b=5 : w.w=5 : l.l=5 : q.q=5
  kb.b=2 : kw.w=2 : kl.l=2 : kq.q=2
  jb.b=1 : jw.w=1 : jl.l=1 : jq.q=1
  rw.w=q BitTst 2
  !CheckEq{rw,-1,"q_const_set"}
  rw=q BitTst kb
  !CheckEq{rw,-1,"q_b_set"}
  rw=q BitTst kw
  !CheckEq{rw,-1,"q_w_set"}
  rw=5 BitTst kq
  !CheckEq{rw,-1,"const_q_set"}
  rw=b BitTst kq
  !CheckEq{rw,-1,"b_q_set"}
  rw=w BitTst kq
  !CheckEq{rw,-1,"w_q_set"}
  rw=l BitTst kq
  !CheckEq{rw,-1,"l_q_set"}
  rw=q BitTst kq
  !CheckEq{rw,-1,"q_q_set"}
  rw=w BitTst jq
  !CheckEq{rw,0,"w_q_clear"}
  rw=5 BitTst 2
  !CheckEq{rw,-1,"const_const_set"}
  rw=5 BitTst 1
  !CheckEq{rw,0,"const_const_clear"}
  rw=b BitTst 2
  !CheckEq{rw,-1,"b_const_set"}
  rw=w BitTst 2
  !CheckEq{rw,-1,"w_const_set"}
  rw=l BitTst 2
  !CheckEq{rw,-1,"l_const_set"}
  rw=b BitTst 1
  !CheckEq{rw,0,"b_const_clear"}
  rw=w BitTst 1
  !CheckEq{rw,0,"w_const_clear"}
  rw=l BitTst 1
  !CheckEq{rw,0,"l_const_clear"}
  rw=q BitTst 1
  !CheckEq{rw,0,"q_const_clear"}
  rw=5 BitTst kb
  !CheckEq{rw,-1,"const_b_set"}
  rw=5 BitTst kw
  !CheckEq{rw,-1,"const_w_set"}
  rw=5 BitTst kl
  !CheckEq{rw,-1,"const_l_set"}
  rw=b BitTst kb
  !CheckEq{rw,-1,"b_b_set"}
  rw=b BitTst kw
  !CheckEq{rw,-1,"b_w_set"}
  rw=b BitTst kl
  !CheckEq{rw,-1,"b_l_set"}
  rw=w BitTst kb
  !CheckEq{rw,-1,"w_b_set"}
  rw=w BitTst kw
  !CheckEq{rw,-1,"w_w_set"}
  rw=w BitTst kl
  !CheckEq{rw,-1,"w_l_set"}
  rw=l BitTst kb
  !CheckEq{rw,-1,"l_b_set"}
  rw=l BitTst kw
  !CheckEq{rw,-1,"l_w_set"}
  rw=l BitTst kl
  !CheckEq{rw,-1,"l_l_set"}
  rw=q BitTst kl
  !CheckEq{rw,-1,"q_l_set"}
  rw=5 BitTst jb
  !CheckEq{rw,0,"const_b_clear"}
  rw=b BitTst jb
  !CheckEq{rw,0,"b_b_clear"}
  rw=w BitTst jw
  !CheckEq{rw,0,"w_w_clear"}
  rw=l BitTst jl
  !CheckEq{rw,0,"l_l_clear"}
  rw=q BitTst jb
  !CheckEq{rw,0,"q_b_clear"}
!EndTestCase

; BitTst under a Long destination: -1 or 0 as under a Word one (a Word
; result, sign-extended)
!TestCase{bittst_long_destination}
  b.b=5 : w.w=5 : l.l=5 : q.q=5
  kb.b=2 : kw.w=2 : kl.l=2 : kq.q=2 : jl.l=1
  rl.l=5 BitTst 2
  !CheckEq{rl,-1,"const_const"}
  rl=b BitTst 2
  !CheckEq{rl,-1,"b_const"}
  rl=w BitTst kw
  !CheckEq{rl,-1,"w_w"}
  rl=l BitTst kl
  !CheckEq{rl,-1,"l_l"}
  rl=q BitTst kb
  !CheckEq{rl,-1,"q_b"}
  rl=w BitTst kq
  !CheckEq{rl,-1,"w_q"}
  rl=l BitTst jl
  !CheckEq{rl,0,"l_l_clear"}
!EndTestCase

; the bit numbers 0, 15, 31 and 32 and more: the number is taken modulo 32
; by the fold and at run time alike (the constants 0 BitSet 15, 0 BitSet 31,
; 0 BitSet 63, 0 BitChg 15 and 0 BitChg 31 are in expr-bitops-fold-high-bits)
!TestCase{bit_numbers}
  l.l=0 : k0.w=0 : k15.w=15 : k31.w=31 : k32.w=32 : k33.w=33 : k63.w=63 : k64.b=64
  rl.l=0 BitSet 0
  !CheckEq{rl,1,"set_0_const"}
  rl=l BitSet k0
  !CheckEq{rl,1,"set_0_var"}
  rl=l BitSet k15
  !CheckEq{rl,$8000,"set_15_var"}
  rl=l BitSet k31
  !CheckEq{rl,$80000000,"set_31_var"}
  rl=0 BitSet 32
  !CheckEq{rl,1,"set_32_const"}
  rl=l BitSet k32
  !CheckEq{rl,1,"set_32_var"}
  rl=0 BitSet 33
  !CheckEq{rl,2,"set_33_const"}
  rl=l BitSet k33
  !CheckEq{rl,2,"set_33_var"}
  rl=l BitSet k63
  !CheckEq{rl,$80000000,"set_63_var"}
  rl=0 BitSet 64
  !CheckEq{rl,1,"set_64_const"}
  rl=l BitSet k64
  !CheckEq{rl,1,"set_64_var"}
  rl=-1 BitClr 31
  !CheckEq{rl,$7FFFFFFF,"clr_31_const"}
  l=-1 : rl=l BitClr k31
  !CheckEq{rl,$7FFFFFFF,"clr_31_var"}
  rl=-1 BitClr 32
  !CheckEq{rl,-2,"clr_32_const"}
  rl=l BitClr k32
  !CheckEq{rl,-2,"clr_32_var"}
  rl=-1 BitClr 15
  !CheckEq{rl,$FFFF7FFF,"clr_15_const"}
  rl=l BitClr k15
  !CheckEq{rl,$FFFF7FFF,"clr_15_var"}
  l=0
  rl=l BitChg k31
  !CheckEq{rl,$80000000,"chg_31_var"}
  rl=0 BitChg 32
  !CheckEq{rl,1,"chg_32_const"}
  rl=l BitChg k32
  !CheckEq{rl,1,"chg_32_var"}
  rl=l BitChg k15
  !CheckEq{rl,$8000,"chg_15_var"}
  l=$80000000
  rw.w=$80000000 BitTst 31
  !CheckEq{rw,-1,"tst_31_const"}
  rw=l BitTst k31
  !CheckEq{rw,-1,"tst_31_var"}
  rw=$80000000 BitTst 63
  !CheckEq{rw,-1,"tst_63_const"}
  rw=l BitTst k63
  !CheckEq{rw,-1,"tst_63_var"}
  rw=$80000000 BitTst 32
  !CheckEq{rw,0,"tst_32_const"}
  rw=l BitTst k32
  !CheckEq{rw,0,"tst_32_var"}
  l=$8000
  rw=l BitTst k15
  !CheckEq{rw,-1,"tst_15_var"}
  rw=$8000 BitTst 15
  !CheckEq{rw,-1,"tst_15_const"}
!EndTestCase

; the result type: BitSet, BitClr and BitChg give a Long also of Byte and
; Word operands (bit 7 of a Byte 128, bit 15 of a Word 32768, not negative),
; BitTst a Word
!TestCase{result_types}
  b.b=0 : w.w=0 : kb7.b=7 : kb15.b=15
  rl.l=b BitSet 7
  !CheckEq{rl,128,"set_byte"}
  rl=b BitSet kb7
  !CheckEq{rl,128,"set_byte_var"}
  rl=w BitSet 15
  !CheckEq{rl,32768,"set_word"}
  rl=w BitSet kb15
  !CheckEq{rl,32768,"set_word_var"}
  rl=b BitChg 7
  !CheckEq{rl,128,"chg_byte"}
  rl=w BitChg kb15
  !CheckEq{rl,32768,"chg_word_var"}
  b=-1 : w=-1
  rl=b BitClr 7
  !CheckEq{rl,-129,"clr_byte"}
  rl=b BitClr kb7
  !CheckEq{rl,-129,"clr_byte_var"}
  rl=w BitClr 15
  !CheckEq{rl,-32769,"clr_word"}
  rl=w BitClr kb15
  !CheckEq{rl,-32769,"clr_word_var"}
  rw.w=w BitTst 15
  !CheckEq{rw,-1,"tst_word"}
  rw=b BitTst kb7
  !CheckEq{rw,-1,"tst_byte_var"}
  rw=1+(b BitTst 7)
  !CheckEq{rw,0,"tst_in_sum"}
  rw=-(w BitTst kb15)
  !CheckEq{rw,1,"tst_negated"}
  rw=0
  If b BitTst 7 Then rw=1
  !CheckEq{rw,1,"tst_in_if"}
  rw=0
  If b BitTst 6 Then rw=1
  !CheckEq{rw,1,"tst_in_if_set"}
  rw=0
  If Not (w BitTst k15) Then rw=1
  !CheckEq{rw,0,"tst_not"}
!EndTestCase

; the operators bind more tightly than every other binary operator
; (docs/blitz2/expression-types.md, the operator table of eval.c): the form
; with constants and the form with variables of the same values agree
!TestCase{precedence_arithmetic}
  va.l=1 : vk.l=2 : vs.l=2
  rl.l=1+1 BitSet 2
  !CheckEq{rl,6,"add_const"}
  rl=va+va BitSet vk
  !CheckEq{rl,6,"add_var"}
  rl=2*1 BitSet 1
  !CheckEq{rl,6,"mul_const"}
  rl=vs*va BitSet va
  !CheckEq{rl,6,"mul_var"}
  rl=9-1 BitChg 1
  !CheckEq{rl,6,"sub_const"}
  rl=9-va BitChg va
  !CheckEq{rl,6,"sub_var"}
  rl=9 Mod 1 BitSet 1
  !CheckEq{rl,0,"mod_const"}
  rl=9 Mod va BitSet va
  !CheckEq{rl,0,"mod_var"}
  rl=7 & 1 BitSet 1
  !CheckEq{rl,3,"amp_const"}
  rl=6 & 1 BitSet 0
  !CheckEq{rl,0,"amp_const_distinct"}
  vb.l=6
  rl=vb & va BitSet 0
  !CheckEq{rl,0,"amp_var_distinct"}
  rl=4 | 1 BitChg 1
  !CheckEq{rl,7,"bar_const"}
  rl=4 | va BitChg va
  !CheckEq{rl,7,"bar_var"}
  rl=1 AND 1 BitSet 1
  !CheckEq{rl,1,"and_const"}
  rl=va AND va BitSet va
  !CheckEq{rl,1,"and_var"}
  rl=4 OR 1 BitSet 1
  !CheckEq{rl,7,"or_const"}
  rl=4 OR va BitSet va
  !CheckEq{rl,7,"or_var"}
  rl=5 EOR 1 BitSet 1
  !CheckEq{rl,6,"eor_const"}
  rl=5 EOR va BitSet va
  !CheckEq{rl,6,"eor_var"}
  rl=3=1 BitSet 1
  !CheckEq{rl,-1,"eq_const"}
  rl=3=va BitSet va
  !CheckEq{rl,-1,"eq_var"}
  rl=3>1 BitSet 1
  !CheckEq{rl,0,"gt_const"}
  rl=3>va BitSet va
  !CheckEq{rl,0,"gt_var"}
  rl=2<1 BitSet 1
  !CheckEq{rl,-1,"lt_const"}
  rl=2<va BitSet va
  !CheckEq{rl,-1,"lt_var"}
!EndTestCase

; ^ and the shifts: 1 LSL 1 BitSet 0 is 1 LSL (1 BitSet 0) = 2 (not
; (1 LSL 1) BitSet 0 = 3), 2 ^ 1 BitSet 1 is 2 ^ (1 BitSet 1) = 8 (the Float
; of ^ is no operand of BitSet)
!TestCase{precedence_power_and_shifts}
  va.l=1 : vz.l=0 : vo.l=1
  rl.l=1 LSL 1 BitSet 0
  !CheckEq{rl,2,"lsl_const"}
  rl=va LSL va BitSet vz
  !CheckEq{rl,2,"lsl_var"}
  rl=8 LSR 1 BitSet 0
  !CheckEq{rl,4,"lsr_const"}
  rl=8 LSR va BitSet vz
  !CheckEq{rl,4,"lsr_var"}
  rl=16 ASR 1 BitSet 0
  !CheckEq{rl,8,"asr_const"}
  rl=16 ASR va BitSet vz
  !CheckEq{rl,8,"asr_var"}
  rl=1 ASL 1 BitSet 0
  !CheckEq{rl,2,"asl_const"}
  rl=va ASL va BitSet vz
  !CheckEq{rl,2,"asl_var"}
  rl.l=2 ^ 1 BitSet 1
  !CheckEq{rl,8,"pow_const"}
  vb.l=2
  rl=vb ^ va BitSet vo
  !CheckEq{rl,8,"pow_var"}
  rl=2 ^ va BitSet 1
  !CheckEq{rl,8,"pow_mixed"}
!EndTestCase

; the operators of one row apply from left to right; a minus sign binds
; most tightly
!TestCase{precedence_chains_and_minus}
  va.l=1 : vk.l=1 : vj.l=2 : vs.l=5 : vz.l=0
  rl.l=1 BitSet 1 BitSet 2
  !CheckEq{rl,7,"set_set_const"}
  rl=va BitSet vk BitSet vj
  !CheckEq{rl,7,"set_set_var"}
  rw.w=5 BitSet 1 BitTst 1
  !CheckEq{rw,-1,"set_tst_const"}
  rw=vs BitSet vk BitTst vk
  !CheckEq{rw,-1,"set_tst_var"}
  rl=7 BitClr 1 BitChg 0
  !CheckEq{rl,4,"clr_chg_const"}
  rl=7 BitClr vk BitChg vz
  !CheckEq{rl,4,"clr_chg_var"}
  rl=-4 BitSet 0
  !CheckEq{rl,-3,"minus_const"}
  vs=4
  rl=-vs BitSet 0
  !CheckEq{rl,-3,"minus_var"}
!EndTestCase

; a Quick bit number is rounded down: the Quick variable that the constant
; 1.5 stands for in expr-bitops-point (a constant with a point is refused by
; the original)
!TestCase{quick_bit_number}
  pa.w=5 : qk.q=1.5 : qz.q=0.5
  rl.l=5 BitSet qk
  !CheckEq{rl,7,"const_quick"}
  rl=pa BitSet qk
  !CheckEq{rl,7,"var_quick"}
  rl=pa BitClr qz
  !CheckEq{rl,4,"clr_half"}
  rl=pa BitChg qk
  !CheckEq{rl,7,"chg_one_and_half"}
!EndTestCase
