; compiler-wend-back-word (#1365) - Wend writes its branch back to While without a
; range check (blitz2.s 1.95 :13837-13845, doendif2); only the branch
; forward out of the loop is compared with 32768.  The branch back is
; longer than that by the code of the condition (6 bytes for While a), so
; a block whose branch forward still fits gets a branch back of 32769 or
; more bytes, and the word written is positive: Wend jumps about 32 KB
; forward instead of back to While.  With While a, a block of 32758 or
; 32760 bytes compiles (BRA displacement $7FFE, $7FFC); 32762 is refused
; with "If Block too Large".  blitz2 1.95 and 2.10 do the same.
; Correct: the data sources of compiler-wend-back-word.test/ end the
; compile with "If Block too Large" at the line of their Wend, as a block
; whose branch forward is too long does.  The case runs a small While
; block, the same before and after a fix.
DEFTYPE .l

!TestCase{small_block}
  n=0
  While n<3
    n+1
  Wend
  !CheckEq{n,3,"while"}
!EndTestCase
