; compiler-quick-literal-data (#1070) - a decimal literal is read as an
; FFP value (24 bits of mantissa), so a Data.q value close to 32768
; (32767.9999, -32767.9999) is rounded to 32768.0 first;
; its integer part 32768 does not fit a Quick, the value becomes a Float,
; and Data.q refuses it as bad data.
; Correct: since #1250 the written value cut down to 1/65536 (32767.9999
; $7FFFFFF9, -32767.9999 $80000007); -32768.0 is -32768 ($80000000); a
; value beyond -32768..32767.99998 is "Bad Data" (literal-data-quick-*).
.quick_data
  Data.q 32767.9999,-32767.9999,-32768.0,32767.5

!TestCase{literal_data}
  Dim buf.l(1) : m.l=&buf(0)
  Restore quick_data
  Read q.q
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFFFFF9","d_32767_9999"}
  Read q.q
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000007","d_m32767_9999"}
  Read q.q
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000000","d_m32768_0"}
  Read q.q
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFF8000","d_32767_5"}
!EndTestCase
