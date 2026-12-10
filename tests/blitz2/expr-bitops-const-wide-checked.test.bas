; expr-bitops-const-wide-checked - with runtime error checking, a constant
; count or bit number whose whole part is beyond the Long range (#1350, an
; extension of the port) is the Long of its low 32 bits and is converted at
; run time as a Long count or bit number of that value: with overflow
; checking on "OverFlow Error" where it is beyond the Word range, as
; l LSL 40000, the Long variable k of the same value and the variable form
; with Quick variables (l LSL (a*b*c)); with overflow checking off the
; value (spec compiler/expression-types, "A shift count is a whole
; number", scenario "A constant count beyond the Long range").  The
; original refuses the constant (blitz2 1.95: "Numeric Over Flow" for
; 1073741824.5): its compile result is the declared deviation of its cells.
; Correct: the values of expr-bitops-const-wide; the error as l LSL k.

!TestCase{count_const}
  l.l=1
  !ExpectError{"OverFlow Error","overflow"}
  r.l=l LSL (1073741824.5*4.5)
  !CheckEq{r,4,"value"}
!EndTestCase

!TestCase{count_variable}
  l.l=1 : k.l=536870914
  !ExpectError{"OverFlow Error","overflow"}
  r.l=l LSL k
  !CheckEq{r,4,"value"}
!EndTestCase

!TestCase{bit_number_const}
  l.l=0
  !ExpectError{"OverFlow Error","overflow"}
  r.l=l BitSet (1073741824.5*4.5)
  !CheckEq{r,4,"value"}
!EndTestCase

; a count whose low 32 bits are in the Word range: no error
!TestCase{count_in_word_range}
  l.l=1
  r.l=l LSL (1073741824.5*4.5-536870912)
  !CheckEq{r,4,"value"}
!EndTestCase

; a whole constant count beyond the Word range: the same error
!TestCase{count_whole}
  l.l=1
  !ExpectError{"OverFlow Error","overflow"}
  r.l=l LSL 40000
  !CheckEq{r,1,"value"}
!EndTestCase
