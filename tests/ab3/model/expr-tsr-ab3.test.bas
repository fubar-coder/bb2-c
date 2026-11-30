; expr-tsr-ab3 (#1235, type-system-rework) - AB3 mode follows the rework's
; rules as blitz2 does (spec compiler/expression-types, "Both compiler
; modes follow the rework's rules" and the AB3 scenario of "The type and
; format of an operation do not depend on the order of its operands"):
; the whole division below a comparison stays whole (x.q=(7/2=3) is -1), a
; Quick left of a shift keeps its fraction (r.l=q LSL 2 is 6), a chain of
; a Long and Quicks gives the same value in both orders; and one case of
; each rule of the expr-tsr tests of tests/blitz2 where AmiBlitz3 v3.14.0
; gives another value: the operation by its operands and not by the
; destination, a whole operation one step wider, every Quick operation in
; 48.16 and the conversion to a Quick saturated, a whole shift in its own
; width, the comparisons on the full value, Not of a Quick, the floor Mod
; with a fraction, Int and Str$ of a 48.16 value, Select/Case compared
; exactly (#1238).
; AmiBlitz3's values are the declared deviations of its cells, each with
; the row of docs/ab3/variant.md that records the difference.
; Correct: the values of the spec's scenarios.
!TestCase{ab3_scenarios}
  q.q=1.5
  xq.q=(7/2=3)
  !CheckQEq{xq,-1,"x_compare"}
  rl.l=q LSL 2
  !CheckEq{rl,6,"r_shift"}
!EndTestCase

!TestCase{ab3_chain_orders}
  l.l=10 : q.q=1.5 : p.q=1.5
  rl.l=(l+q+p) AND 255
  !CheckEq{rl,13,"and_long_first"}
  r2l.l=(q+p+l) AND 255
  !CheckEq{r2l,13,"and_long_last"}
!EndTestCase

!TestCase{ab3_rules}
  b.b=100 : c.b=100 : w.w=200 : q2.q=300 : p2.q=300 : r3.q=0.25
  xb.b=b+c
  !CheckEq{xb,-56,"b_sum_wraps_at_the_destination"}
  yq.q=w/9
  !CheckEq{Peek.l(&yq),$001638E3,"w_over_9_under_a_quick"}
  zq.q=q2*p2*r3
  !CheckQEq{zq,22500,"product_in_48_16"}
  uq.q=1 LSR 7
  !CheckEq{Peek.l(&uq),$00000200,"shift_at_the_top"}
!EndTestCase

; the operation takes its type from its operands, the destination only
; converts the result (expr-tsr-order, -float, -div-whole)
!TestCase{ab3_destination}
  base.l=2097152 : q.q=1.5 : w.w=3 : v.w=4 : l.l=10 : p.q=2.75 : f.f=0.5
  adr.l=base+q*4
  !CheckEq{adr,2097158,"base_plus_scaled_quick"}
  xw.w=w+v+q*2
  !CheckEq{xw,10,"words_and_a_quick_under_a_word"}
  rl.l=l+q+p
  !CheckEq{rl,14,"long_and_quicks"}
  r2l.l=NOT (l+q+q)
  !CheckEq{r2l,-14,"not_of_a_chain"}
  r3l.l=q+f
  !CheckEq{r3l,2,"quick_and_float"}
  s.q=7
  r4l.l=s/2*2
  !CheckEq{r4l,7,"quick_quotient"}
!EndTestCase

; every Quick operation in 48.16; the conversion of a 48.16 value to a
; Quick saturates, of a whole value wraps, a minus sign of a Quick at the
; top under a Quick wraps (the 16.16 neg.l; expr-tsr-conv-quick,
; -whole-width, -intrinsic, -print)
!TestCase{ab3_quick48}
  b.b=3 : q.q=1.5 : l.l=100000 : m.q=-32768
  xq.q=b+100000
  !CheckEq{Peek.l(&xq),$86A30000,"whole_sum_wrapped"}
  yq.q=q*40000
  !CheckEq{Peek.l(&yq),$7FFFFFFF,"product_saturated"}
  zq.q=l
  !CheckEq{Peek.l(&zq),$86A00000,"long_wrapped"}
  uq.q=-m
  !CheckEq{Peek.l(&uq),$80000000,"unary_minus_wraps"}
  il.l=Int(q+l)
  !CheckEq{il,100001,"int_beyond_the_quick_range"}
  il=Int(-q-l)
  !CheckEq{il,-100001,"int_below_the_quick_range"}
  a$=Str$(q+l)
  !CheckStrEq{a$,"100001.5","str_beyond_the_quick_range"}
!EndTestCase

; a whole operand's LSR in its own width (expr-tsr-shift)
!TestCase{ab3_shift_width}
  w.w=-3
  xw.w=w LSR 3
  !CheckEq{xw,8191,"word_lsr"}
!EndTestCase

; comparisons and conditions on the full 48.16 value (expr-tsr-compare)
!TestCase{ab3_compare}
  q.q=20000.5
  rl.l=0
  If q+q>40000 Then rl=1
  !CheckEq{rl,1,"if_sum_beyond_the_range"}
  r2l.l=(q+q>40000)
  !CheckEq{r2l,-1,"value_sum_beyond_the_range"}
  r3l.l=0
  While q+q>40000 AND r3l<1
    r3l+1
  Wend
  !CheckEq{r3l,1,"while_sum_beyond_the_range"}
!EndTestCase

; Not of a Quick is Not of its whole part (expr-tsr-bitop)
!TestCase{ab3_not}
  h.q=-1
  h=NOT h
  !CheckQEq{h,0,"not_of_a_quick"}
!EndTestCase

; Mod of a fraction keeps it (expr-tsr-mod)
!TestCase{ab3_mod}
  q.q=7.5
  xq.q=q MOD 2
  !CheckQEq{xq,1.5,"mod_of_a_fraction"}
!EndTestCase

; Select/Case compares each Case exactly, in the wider of the two types
; (#1238; tests/blitz2/select-case-exact)
!TestCase{ab3_select}
  w.w=3 : l.l=70003 : f.f=3.5 : b.b=-1 : r.w=0
  Select w
    Case 3.5 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_point"}
  Select w
    Case f : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_float"}
  w=4467
  Select w
    Case l : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"word_long"}
  Select b
    Case 255 : r=1
    Case -1 : r=3
    Default : r=2
  End Select
  !CheckEq{r,3,"byte_255"}
  w=3
  Select w
    Case 3 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"word_equal"}
!EndTestCase
