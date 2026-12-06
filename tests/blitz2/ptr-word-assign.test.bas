; ptr-word-assign - a Word value assigned to a Long pointer variable is
; converted as for any Long destination (BB2 mode; AB3 mode applies its own
; type rule there).
!TestCase{ptr_word}
  w.w = 4 : *p.l = w
  !CheckEq{*p,4,"l1"}
!EndTestCase
