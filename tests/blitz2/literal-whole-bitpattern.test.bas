; literal-whole-bitpattern (#1248) - the whole literals that keep
; compiling when a literal of 2^32 and more is refused: up to 4294967295
; a whole literal is the Long of its bit pattern, as in the original
; (spec compiler/expression-types, "A whole literal that does not fit a
; Long is refused", scenario "The bit patterns of a Long stay").
; Correct: the values below, in the port and in the original.
!TestCase{bit_patterns}
  r.l=2147483647
  !CheckEq{r,$7FFFFFFF,"long_max"}
  r=-2147483648
  !CheckEq{r,$80000000,"long_min"}
  r=4294967295
  !CheckEq{r,-1,"all_ones"}
  r=$FFFFFFFF
  !CheckEq{r,-1,"hex_all_ones"}
  r=3000000000
  !CheckEq{r,-1294967296,"bit_pattern"}
  Restore long_data
  Read r
  !CheckEq{r,-1,"data_all_ones"}
!EndTestCase

.long_data
  Data.l 4294967295
