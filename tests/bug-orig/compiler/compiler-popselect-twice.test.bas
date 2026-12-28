; compiler-popselect-twice - two Pop Select in a row leave two nested Selects:
; the compiler takes the innermost Select for both of them (popselect2,
; blitz2.s:3460), so the size of the inner value is removed twice.  A Word
; Select inside a Long one leaves a7 2 bytes too low; with runtime error
; checking the second Pop Select stops the program with "End
; Select/Case/Default without Select".  Two Selects of one size work.
; Correct: a7 is the same as before the outer Select.
DEFTYPE .l

!TestCase{word_in_long}
  w.w=5:l=5
  MOVE.l a7,d0:PutReg d0,sp0
  Select l
    Case 5
      Select w
        Case 5:Pop Select:Pop Select:Goto pt_out
      End Select
  End Select
.pt_out
  MOVE.l a7,d0:PutReg d0,sp1
  GetReg d0,sp0:MOVE.l d0,a7
  !CheckEq{sp1-sp0,0,"stack"}
!EndTestCase
