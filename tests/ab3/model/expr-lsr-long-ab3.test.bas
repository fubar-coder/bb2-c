; expr-lsr-long-ab3 (#1244) - AB3 mode shares the expression typing of
; blitz2 (tests/blitz2/expr-lsr-long.test.bas): LSR of a Byte or Word left
; operand was shifted in its own width, so x.w=w LSR 3 with w.w=-3 gave
; 8191 and -8 LSR 1 32764.
; Correct: a whole left operand of LSR and ASR is converted to a Long and
; shifted in 32 bits, as the original and AmiBlitz3: -1, 2147483644 and
; 268435455 for a hex mask, a named constant and On.  A Quick left operand
; and the shift exception under a Quick destination keep their rules.
!TestBatchInit
  vw.w=3 : w.w=-3 : b.b=-8
  rl.l=0 : x.w=0
  #kn=$FFFFFFFF
!EndTestBatchInit

!TestCase{ab3_lsr_long}
  rl=$FFFFFFFF LSR 4
  !CheckEq{rl,268435455,"hex_mask"}
  rl=-1 LSR 4
  !CheckEq{rl,268435455,"minus_one"}
  rl=($FFFFFFFF LSR 28)+vw
  !CheckEq{rl,18,"hex_mask_in_a_sum"}
  rl=#kn LSR 4
  !CheckEq{rl,268435455,"named_constant"}
  rl=On LSR 4
  !CheckEq{rl,268435455,"on"}
  x=w LSR 3
  !CheckEq{x,-1,"word_under_a_word"}
  rl=b LSR 1
  !CheckEq{rl,2147483644,"byte_under_a_long"}
  rl=-8 LSR 1
  !CheckEq{rl,2147483644,"negated_constant"}
  rl=$FFFF0000 LSR 4
  !CheckEq{rl,268431360,"long_mask"}
!EndTestCase

!TestCase{ab3_asr_long}
  rl=b ASR 1
  !CheckEq{rl,-4,"byte"}
  x=w ASR 1
  !CheckEq{x,-2,"word"}
!EndTestCase

!TestCase{ab3_quick_unchanged}
  qn.q=-1.5 : vb.b=-3
  rq.q=qn LSR 1
  !CheckQEq{rq,32767.25,"quick_lsr"}
  rq=vb LSR 3
  !CheckQEq{rq,8191.625,"shift_exception"}
!EndTestCase
