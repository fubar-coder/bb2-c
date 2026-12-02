; modlib-word-min-mod (#1237) - a Word Mod of -32768 by -1 (modlib's
; domodword): the quotient 32768 does not fit DIVS.W's word, which leaves
; d0 as the dividend extended ($FFFF8000), and the low word after the
; SWAP, -1, is taken as the remainder: the original gives -2 (the divisor
; added to it), the port -1 (the floor rule of #1197 adds nothing for the
; same sign).
; Correct: the remainder 0, as for every other divisor that divides -32768.
; Note: Long Mod (-2147483648 Mod -1) uses domodlong's DIVU path and is
; not affected by #1237; the constant expression -32768 Mod -1 is Long
; Mod (constant -32768 is Long class), also domodlong. The port's compiler
; compiles a Quick Mod inline with p5qmod (in eval.c), DIVU on magnitudes,
; no overflow, so domodquick ($D403) is not reached from a program it
; compiles; the original compiler 1.95 gives -2 for the Quick case.
!TestCase{word_min}
  w1.w=-32768 : w2.w=-1 : rw.w=5
  rw=w1 Mod w2
  !CheckEq{rw,0,"remainder"}
  w2=2
  rw=w1 Mod w2
  !CheckEq{rw,0,"divisor_2"}
!EndTestCase

!TestCase{long_min}
  ; Long case: -2147483648 Mod -1 through domodlong's DIVU path gives 0
  l1.l=-2147483648 : l2.l=-1 : rl.l=0
  rl=l1 Mod l2
  !CheckEq{rl,0,"long_remainder"}
!EndTestCase

!TestCase{constants_word_min}
  ; A constants case whose value equals the variable form
  rw2.w=-32768 Mod -1
  !CheckEq{rw2,0,"constants_remainder"}
!EndTestCase

!TestCase{quick_min}
  ; Quick case: q1.q=-32768 : q2.q=-1 : rq.q=q1 Mod q2 gives 0
  ; the port's compiler compiles it inline (p5qmod); 1.95 gives -2
  q1.q=-32768 : q2.q=-1 : rq.q=0
  rq=q1 Mod q2
  !CheckEq{rq,0,"quick_remainder"}
!EndTestCase
