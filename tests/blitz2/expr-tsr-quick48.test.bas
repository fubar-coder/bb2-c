; expr-tsr-quick48 (#1235, type-system-rework) - an operation with a Quick
; operand is computed in 48.16 (spec compiler/expression-types, "An
; operation with a Quick is computed in 48.16"): both operands are
; converted to 48.16 and the exact result computed there; a product or
; quotient is cut down to 1/65536; a 48.16 value wraps beyond 48 integer
; bits, so no intermediate leaves its format at the Quick range.
; The original computes in 16.16 and wraps an intermediate beyond the Quick
; range (q+20000 -25536, q*p*r 6116); its values are the declared
; deviations.
; Correct: the values of the spec's scenarios.
!TestCase{products_beyond_the_range}
  q=300 : p=300 : r=0.25
  xq.q=q*p*r
  !CheckQEq{xq,22500,"x_product"}
  yq.q=r*q*p
  !CheckQEq{yq,22500,"y_product"}
!EndTestCase

!TestCase{print_sum_beyond_the_range}
  q=20000
  NPrint q+20000
!EndTestCase

; the cut of a product under a Long: down, not towards zero
!TestCase{cut_under_long}
  q=-0.5 : p=1/65536
  rl.l=q*p
  !CheckEq{rl,-1,"r_long"}
!EndTestCase

; A Long constant (beyond the Word range) as LEFT operand beside a Quick:
; the operation is the 48.16 operation of its variable form.  The
; original reads such a constant under a Quick as a Long and divides or
; multiplies whole numbers (40000/vq gives 20000, 40000*vq 14464) or
; wraps; a 48.16 result beyond the Quick range saturates at $7FFFFFFF for
; a product and a shift, as in the variable form.
!TestCase{long_constant_left_under_a_quick}
  vq.q=2.75 : vw.w=3 : sn.w=2 : rq.q=0
  rq=40000/vq
  !CheckEq{Peek.l(&rq),$38D1745D,"div_quick"}
  rq=40000/vw
  !CheckEq{Peek.l(&rq),$34155555,"div_word"}
  rq=65537/vw
  !CheckEq{Peek.l(&rq),$5555AAAA,"div_65537_word"}
  rq=40000*vq
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"mul_saturated"}
  rq=65537 LSR sn
  !CheckEq{Peek.l(&rq),$40004000,"lsr_fraction"}
  rq=-40000 LSR vw
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"lsr_negative_saturated"}
  rq=3-40000+vq
  !CheckEq{Peek.l(&rq),$63C5C000,"sum_fraction_kept"}
!EndTestCase
