; expr-bitops-const-left (#1295) - BitSet and BitChg of a constant left
; operand with a variable bit number, under a Long, a Word and a Byte
; destination.  A constant of the Byte class (0, $80) is typed like a
; variable of that class, so the bit number 15 or 31 is a bit of the Long
; result; the fold of two constants is #1303.  The run-time form is typed
; by the fix of #1299.
; Correct: the values of the checks, those of blitz2 1.95.

!TestCase{const_left_long}
  k.b=15 : kk.b=31 : k7.b=7
  rl.l=0 BitSet k
  !CheckEq{rl,$8000,"set_15"}
  rl=0 BitSet kk
  !CheckEq{rl,$80000000,"set_31"}
  rl=0 BitChg kk
  !CheckEq{rl,$80000000,"chg_31"}
  rl=0 BitChg k
  !CheckEq{rl,$8000,"chg_15"}
  rl=$80 BitSet k
  !CheckEq{rl,$8080,"80_set_15"}
  rl=$80 BitSet kk
  !CheckEq{rl,$80000080,"80_set_31"}
  rl=$80 BitSet k7
  !CheckEq{rl,$80,"80_set_7"}
  rl=$80 BitChg k7
  !CheckEq{rl,0,"80_chg_7"}
  rl=$80 BitClr k7
  !CheckEq{rl,0,"80_clr_7"}
!EndTestCase

!TestCase{const_left_word}
  k.b=15 : kk.b=31 : k7.b=7
  rw.w=0 BitSet k7
  !CheckEq{rw,$80,"set_7"}
  rw=$80 BitSet k
  !CheckEq{rw,-32640,"80_set_15"}
  rw=$80 BitChg k7
  !CheckEq{rw,0,"80_chg_7"}
!EndTestCase

!TestCase{const_left_byte}
  k.b=15 : k7.b=7 : k0.b=0
  rb.b=0 BitSet k0
  !CheckEq{rb,1,"set_0"}
  rb=0 BitSet k7
  !CheckEq{rb,-128,"set_7"}
  rb=$80 BitChg k7
  !CheckEq{rb,0,"80_chg_7"}
!EndTestCase

!TestCase{word_dest_bit15}
  k.b=15 : kl.l=15
  rw.w=0 BitSet 15
  !CheckEq{rw,-32768,"const"}
  rw=0 BitSet k
  !CheckEq{rw,-32768,"byte_var"}
  rw=0 BitSet kl
  !CheckEq{rw,-32768,"long_var"}
  rw=0 BitChg k
  !CheckEq{rw,-32768,"chg_var"}
!EndTestCase

; BitSet 16 cuts to the word: the bit is lost, the result is 0 (no error).
!TestCase{word_dest_bit16}
  k.b=16 : kl.l=16
  rw.w=1
  rw=0 BitSet 16
  !CheckEq{rw,0,"const"}
  rw=1
  rw=0 BitSet k
  !CheckEq{rw,0,"byte_var"}
  rw=1
  rw=0 BitSet kl
  !CheckEq{rw,0,"long_var"}
!EndTestCase
