; compiler-repeat-block-word (#1348) - Forever and Until test only the low
; word of the distance back to Repeat (blitz2.s 1.95 :13235-13236 and
; :13256-13257, tst/bpl of the long distance): a Repeat block of about
; 64 KB (a distance of 65537 to 98304 bytes) compiles, and its branch back
; gets the low word of the distance, a short branch forward into the block.
; If, While, For and Case compare the whole distance and refuse such a
; block.  blitz2 1.95 and 2.10 compile the data sources of
; compiler-repeat-block-word.test/ (66000 and 70000 bytes before Forever,
; 65530 before Until).
; Correct: each of them ends the compile with "Repeat Block too large" at
; the line of its Forever or Until.  The case runs a small Repeat block
; closed by Forever and by Until, the same before and after the fix.
DEFTYPE .l

!TestCase{small_blocks}
  n=0
  Repeat
    n+1
    If n=3 Then Goto forever_out
  Forever
  forever_out:
  !CheckEq{n,3,"forever"}
  m=0
  Repeat
    m+1
  Until m=4
  !CheckEq{m,4,"until"}
!EndTestCase
