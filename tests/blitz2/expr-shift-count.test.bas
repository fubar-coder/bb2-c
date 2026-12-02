; expr-shift-count - a shift count that is negative or from 32 on.  The
; 68000 takes the count of a register shift modulo 64 (the compiler emits
; lsl.l Dx,Dy, blitz2.s:9526-9567): a count of 32 to 63 shifts everything
; out (LSL, LSR, ASL: 0; ASR of a negative number: -1), a negative count
; is its value modulo 64 (-2 is 62: also 0 and -1), and 64 and 66 are 0
; and 2.  A constant count gives the same as a variable count (the fold
; of a constant shift, expr-fold-shift, takes the same modulo).  The
; original and the port agree: no deviations.
; Correct: the values of the variable and the constant forms, per type of
; the left operand (Long, Word, Quick).
!TestCase{negative_variable_count}
  l.l=256 : m.l=-256 : w.w=256 : w1.w=0 : w2.w=2 : q.q=256
  rl.l=l LSL (w1-w2)
  !CheckEq{rl,0,"l_lsl"}
  rl=l LSR (w1-w2)
  !CheckEq{rl,0,"l_lsr"}
  rl=l ASR (w1-w2)
  !CheckEq{rl,0,"l_asr"}
  rl=m ASR (w1-w2)
  !CheckEq{rl,-1,"m_asr"}
  rl=l ASL (w1-w2)
  !CheckEq{rl,0,"l_asl"}
  rl=m ASL (w1-w2)
  !CheckEq{rl,0,"m_asl"}
  rw.w=w LSL (w1-w2)
  !CheckEq{rw,0,"w_lsl"}
  rw=w LSR (w1-w2)
  !CheckEq{rw,0,"w_lsr"}
  rq.q=q LSL (w1-w2)
  !CheckEq{Peek.l(&rq),0,"q_lsl"}
  rq=q ASR (w1-w2)
  !CheckEq{Peek.l(&rq),0,"q_asr"}
!EndTestCase

!TestCase{variable_count_from_32}
  l.l=256 : w1.w=0
  rl.l=l LSL (w1+31)
  !CheckEq{rl,0,"count_31"}
  rl=l LSL (w1+32)
  !CheckEq{rl,0,"count_32"}
  rl=l LSL (w1+64)
  !CheckEq{rl,256,"count_64"}
  rl=l LSL (w1+66)
  !CheckEq{rl,1024,"count_66"}
!EndTestCase

!TestCase{negative_constant_count}
  l.l=256 : m.l=-256
  rl.l=l LSL -2
  !CheckEq{rl,0,"l_lsl"}
  rl=l LSR -2
  !CheckEq{rl,0,"l_lsr"}
  rl=l ASR -2
  !CheckEq{rl,0,"l_asr"}
  rl=m ASR -2
  !CheckEq{rl,-1,"m_asr"}
  rl=l ASL -2
  !CheckEq{rl,0,"l_asl"}
  rl=256 LSL -2
  !CheckEq{rl,0,"const_lsl"}
  rl=256 LSR -2
  !CheckEq{rl,0,"const_lsr"}
  rl=-256 ASR -2
  !CheckEq{rl,-1,"const_asr"}
  rl=l LSL (0-2)
  !CheckEq{rl,0,"l_lsl_difference"}
!EndTestCase

!TestCase{constant_count_32}
  l.l=256
  rl.l=l LSL 32
  !CheckEq{rl,0,"l_lsl"}
  rl=256 LSL 32
  !CheckEq{rl,0,"const_lsl"}
!EndTestCase
