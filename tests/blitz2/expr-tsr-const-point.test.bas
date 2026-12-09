; expr-tsr-const-point (#1235, type-system-rework; #1230, #1231) - a
; constant with a point is read by its operands (spec compiler/expression-
; types, "A constant with a point is read by its operands"): never whole;
; a Quick when its value is exact in 16.16 or when a Quick is the other
; operand of the same operator (also under a unary minus), else the Float
; of the written value; read as a Quick it is its written value cut down
; to 1/65536 (#1250; the original's FFP value cut: $75314D00 for
; q2+30000.3).  The original's values (3/2.0 is 1, #1231) are the
; declared deviations.
; Correct: the values of the spec's scenarios.
!TestCase{print_point_and_no_fraction}
  NPrint 3/2.0
  NPrint 7/2.0+0.5
!EndTestCase

!TestCase{beside_a_quick}
  q=0.1
  rl.l=0
  If q=0.1 Then rl=1
  !CheckEq{rl,1,"if_equal"}
  xq.q=(0.1=0.1)
  !CheckQEq{xq,-1,"x_two_constants"}
  yq.q=(1.3<1.3)
  !CheckQEq{yq,0,"y_less"}
!EndTestCase

!TestCase{under_a_unary_minus}
  q=3 : q2=1
  xq.q=q+(-0.1)
  !CheckEq{Peek.l(&xq),$0002E667,"x_minus_constant"}
  yq.q=q2+30000.3
  !CheckEq{Peek.l(&yq),$75314CCC,"y_beyond_exact"}
!EndTestCase

!TestCase{print_under_a_unary_minus}
  q3=157
  NPrint q3*(-0.3)
!EndTestCase

!TestCase{beside_whole_numbers}
  l.l=-3 : l2.l=100
  rl.l=l*0.5
  !CheckEq{rl,-2,"r_exact_half"}
  r2l.l=l2*0.1
  !CheckEq{r2l,10,"r2_tenth"}
!EndTestCase

!TestCase{print_beside_whole_numbers}
  l3.l=1000000
  NPrint l3*0.001
!EndTestCase

!TestCase{beside_a_quick_variable}
  q=1
  xq.q=q+0.1
  !CheckEq{Peek.l(&xq),$00011999,"x_sum"}
!EndTestCase

; The two value changes this rule brings to CD example programs (accepted
; as consequences of the rule, 2026-11-29).  CHECKS.BB2:40 of BUI7/MARBLES
; is `j=j+(Joyx(1)*0.07)`, j a Quick, Joyx a Word: 0.07 beside a Word is
; read by its operands, so the Float of the written value, where the
; original reads it as a Quick; the Float result is cut towards zero to the
; Quick (the decision of 2026-11-30, "review 1's questions"), so a step of
; the factor -1 is -4587/65536 and the factor 1 gives 4587, as in the
; original.
!TestCase{cd_checks_joystick_step}
  j.q=0 : w.w=-1
  j=j+(w*0.07)
  !CheckEq{Peek.l(&j),-4587,"minus_one"}
  j2.q=0 : w2.w=1
  j2=j2+(w2*0.07)
  !CheckEq{Peek.l(&j2),4587,"plus_one"}
!EndTestCase

; WBSNAKE.BB2:45 of the same CD is `x1.f=x+Cos((a1/180.0)*Pi)*r`, a1 a
; Word: 180.0 is exact in 16.16, so a Quick, and the quotient is a Quick
; cut to 16.16 where the original divides as Floats, converted to a Float
; as a Quick variable of its value (#1289); the same quotient at the root
; under a Float destination stays the Float quotient (the Float at the
; top, the spec's exception D), in both.
!TestCase{cd_wbsnake_angle}
  a1.w=60 : r.f=1 : wx.f=12
  t.f=(a1/180.0)*r
  !CheckEq{Peek.l(&t),$AAAA003F,"product"}
  t2.f=a1/180.0
  !CheckEq{Peek.l(&t2),$AAAAAB3F,"root_quotient"}
  x1.f=wx+Cos((a1/180.0)*Pi)*r
  !CheckEq{Peek.l(&x1),$C8000F44,"cos_term"}
!EndTestCase

; Each unary minus before a constant with a point negates it, also two,
; three or four of them in a row and a minus before a parenthesised
; negative constant: the value is the constant's with the signs applied,
; then converted to the destination (rounded down), without one printed as
; it is.  A run of minus signs is one node of the typing pass; its value
; follows the number of signs (the same for a whole constant: - -128).
!TestCase{double_unary_minus}
  rl.l=- -1.5 : !CheckEq{rl,1,"long"}
  rw.w=- -1.5 : !CheckEq{rw,1,"word"}
  rb.b=- -1.5 : !CheckEq{rb,1,"byte"}
  rp.l=-(-1.5) : !CheckEq{rp,1,"long_paren"}
  r3.l=- - -1.5 : !CheckEq{r3,-2,"long_three"}
  r4.l=- - - -1.5 : !CheckEq{r4,1,"long_four"}
  rs.l=- -1.25*2 : !CheckEq{rs,2,"long_product"}
  rk.l=- -128 : !CheckEq{rk,128,"long_whole"}
  a$=Str$(- -1.5) : !CheckStrEq{a$,"1.5","str"}
  rc.l=0 : If - -1.5=1.5 Then rc=1
  !CheckEq{rc,1,"compare"}
  Dim ia.l(3) : ia(1)=17
  vv.l=ia(- -1.5) : !CheckEq{vv,17,"index"}
  rf.f=- -1.5 : !CheckEq{Peek.l(&rf),$C0000041,"float"}
  rf3.f=- - -1.5 : !CheckEq{Peek.l(&rf3),$C00000C1,"float_three"}
!EndTestCase

!TestCase{print_double_unary_minus}
  NPrint - -1.5
  NPrint -(-1.5)
  NPrint - - -1.5
  NPrint - -128
!EndTestCase

; A constant with a point on the LEFT of a comparison is read as on the
; right: a Quick beside a Quick variable (0.1=q1 is true, #1230, the
; original compares the Quick against its 16.16 cut and says false), the
; Float of its text beside a Float variable (0.1=f1), never whole (2.0=vw
; is false for vw=3, as for a Quick variable); a whole division beside the
; constant keeps its fraction (1.25<vw/2 with vw=3: 1.25<1.5).
!TestCase{constant_left_of_a_comparison}
  q1.q=0.1 : f1.f=0.1 : vw.w=3 : rl.l=0
  If 0.1=q1 Then rl=1
  !CheckEq{rl,1,"quick_equal"}
  rl=0 : If 0.1=f1 Then rl=1
  !CheckEq{rl,1,"float_equal"}
  rl=0 : If 2.0=vw Then rl=1
  !CheckEq{rl,0,"point_zero_whole_word"}
  rl=0 : If 1.25<vw/2 Then rl=1
  !CheckEq{rl,1,"less_half_division"}
  rl=0 : If 1.25<7/vw Then rl=1
  !CheckEq{rl,1,"less_division_right"}
!EndTestCase

; A Float constant on the left of a chain stays a Float of its text where
; the chain's top operation has none of its own: 0.1-vq-vw gives the
; Float -5.650009 (0.1 is read as a Quick beside vq in the inner minus),
; where the original gives -5.65; 0.1*vw in vl-(0.1*vw) is a Float
; product, and its Float result is converted (saturated) to the Quick,
; where the original wraps.
!TestCase{constant_left_in_a_chain}
  vq.q=2.75 : vw.w=3 : vl.l=100000 : rf.f=0 : rq.q=0
  rf=0.1-vq-vw
  !CheckEq{Peek.l(&rf),$B4CCE0C3,"float_chain"}
  rq=vl-(0.1*vw)
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"quick_float_product"}
!EndTestCase
