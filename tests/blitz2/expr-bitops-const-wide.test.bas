; expr-bitops-const-wide - a constant operand of a bit operator or NOT, a
; bit number or a shift count with a fraction whose whole part is beyond
; the Long range is the low 32 bits of its whole part, rounded down, as its
; variable form computes it (#1350, an extension of the port; the user's
; decision of 2026-12-10, option (a); spec compiler/expression-types, "Bit
; operators take the whole part of a fraction" and "A shift count is a
; whole number"; the warning constfrac: tests/blitz2/compiler-cli,
; warn_constfrac; with runtime error and overflow checking:
; expr-bitops-const-wide-checked).  The original refuses them (the first,
; the literal 1073741824.5, with "Numeric Over Flow"): its compile result
; is the declared deviation of its cells.
; Correct: the low 32 bits of the whole part, computed by hand
; (1073741824.5*4.5 = 4831838210.25: 536870914; 30000.5*30000.5*30000.5 =
; 27001350022500.125: -1109367452; $80000000-1.5 = -2147483649.5:
; 2147483646; 0.5 LSL 48, the 48.16 value -2^47: 0), each equal to the
; variable form with Quick variables of the same value where a Quick holds
; its operands.

!TestCase{and_operand}
  l.l=-1 : q.q=30000.5
  r.l=l AND (1073741824.5*4.5)
  !CheckEq{r,536870914,"and_const"}
  r=l AND (30000.5*30000.5*30000.5)
  !CheckEq{r,-1109367452,"and_cube"}
  r2.l=l AND (q*q*q)
  !CheckEq{r2,r,"and_cube_variable"}
  r=(1073741824.5*4.5) AND l
  !CheckEq{r,536870914,"and_left"}
  r=l OR (1073741824.5*4.5)
  !CheckEq{r,-1,"or_const"}
  r=0 EOR (1073741824.5*4.5)
  !CheckEq{r,536870914,"eor_const"}
!EndTestCase

!TestCase{not_operand}
  a.q=-32768 : b.q=-32768 : c.q=-2 : d.q=1.5
  r.l=Not ($80000000-1.5)
  !CheckEq{r,-2147483647,"not_const"}
  r2.l=Not (a*b*c-d)
  !CheckEq{r2,r,"not_variable"}
!EndTestCase

; the count is the Long of its low 32 bits, as in its variable form with
; Quick variables (l LSL (a*b*c), a=b=32767.5, c=4.5: 2, measured), and is
; shifted as a Long count of that value (k, k2); with runtime error and
; overflow checking on: expr-bitops-const-wide-checked
!TestCase{shift_count}
  l.l=1 : k.l=536870914 : k2.l=536723457
  r.l=l LSL (1073741824.5*4.5)
  !CheckEq{r,4,"lsl_const"}
  r2.l=l LSL k
  !CheckEq{r2,r,"lsl_variable"}
  r=l LSL (32767.5*32767.5*4.5)
  !CheckEq{r,2,"lsl_product"}
  r2=l LSL k2
  !CheckEq{r2,r,"lsl_product_variable"}
!EndTestCase

!TestCase{bit_number}
  l.l=0 : a.q=32767.5 : b.q=32767.5 : c.q=4.5
  r.l=l BitSet (32767.5*32767.5*4.5)
  r2.l=l BitSet (a*b*c)
  !CheckEq{r2,r,"bitset_variable"}
!EndTestCase

!TestCase{wrapped_48_16}
  l.l=-1 : h.q=0.5 : s.l=48
  r.l=l AND (0.5 LSL 48)
  !CheckEq{r,0,"and_shift48"}
  r2.l=l AND (h LSL s)
  !CheckEq{r2,r,"and_shift48_variable"}
  r=Not (0.5 LSL 48)
  !CheckEq{r,-1,"not_shift48"}
  r=l LSR (0.5 LSL 48)
  !CheckEq{r,-1,"count_shift48"}
  r2=l LSR (h LSL s)
  !CheckEq{r2,r,"count_shift48_variable"}
!EndTestCase

!TestCase{condition}
  l.l=-1 : r.l=0 : r2.l=0
  If l AND (1073741824.5*4.5) Then r=1
  !CheckEq{r,1,"if_true"}
  If l AND (0.5 LSL 48) Then r2=1
  !CheckEq{r2,0,"if_false"}
!EndTestCase

!TestCase{float_destination}
  l.l=-1 : q.q=30000.5
  rf.f=l AND (30000.5*30000.5*30000.5)
  rf2.f=l AND (q*q*q)
  !CheckFltNear{rf,rf2,0,"and_float_variable"}
  !CheckFltNear{rf,-1109367452.0,256.0,"and_float"}
!EndTestCase
