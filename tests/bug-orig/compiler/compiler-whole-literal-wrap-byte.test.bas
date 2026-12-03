; compiler-whole-literal-wrap-byte (#1248) - a whole number of 2^32 and
; more whose wrapped value is a Byte.
; BUG(orig) (#1248): the add of the reader carries and the value wraps
; to 5, which is typed a Byte: b.b=4294967301 is 5.
; Correct: "Numeric Over Flow" at the line of the literal; nothing runs.
!TestCase{whole_wrap_byte}
  b.b=4294967301
  !CheckEq{b,5,"b_wrapped"}
!EndTestCase
