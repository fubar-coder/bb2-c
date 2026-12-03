; compiler-quick-literal-wrap (#1070) - a decimal literal is read as an
; FFP value (24 bits of mantissa), so a Quick literal close to 32768
; (32767.9999, 32767.99998) is rounded to 32768.0 and its assignment to a
; Quick wraps to -32768: the sign of the value is lost.
; Correct: since #1250 the written value cut down to 1/65536 (32767.9999
; $7FFFFFF9, 32767.99998 $7FFFFFFE, 32767.998 $7FFFFF7C); a value of
; 32768 and more under a Quick is the largest Quick of its sign
; ($7FFFFFFF, $80000000 for a negated one: 32768.0, -32768.00001); a
; minus negates the value ("-32767.9999" $80000007); "--" negates twice;
; "-(32767.9999)" negates the bracket's value.  (#1070's fix gave the FFP
; value 32768.0 the value $7FFFFFFF.)
!TestCase{literal_wrap}
  Dim buf.l(1) : m.l=&buf(0)
  q.q=32767.9999
  Poke.q m,q : i.l=Peek.w(m) : r.l=(q>0) : s$=Hex$(Peek.l(m))
  !CheckEq{i,32767,"a_int"}
  !CheckEq{r,-1,"a_positive"}
  !CheckStrEq{s$,"7FFFFFF9","a_hex"}
  q=32767.99998
  Poke.q m,q : i.l=Peek.w(m) : r.l=(q>0) : s$=Hex$(Peek.l(m))
  !CheckEq{i,32767,"b_int"}
  !CheckEq{r,-1,"b_positive"}
  !CheckStrEq{s$,"7FFFFFFE","b_hex"}
  q=32768.0
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFFFFFF","c_32768_0"}
  q=32767.998
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFFFF7C","d_32767_998"}
  q=32767.5
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFF8000","e_32767_5"}
  q=-32768
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000000","f_m32768"}
  q=-32768.00001
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000000","g_m32768_00001"}
  q=-32767.9999
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000007","h_m32767_9999"}
  q=-32767.5
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80008000","i_m32767_5"}
  q=--32767.9999
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"7FFFFFF9","j_double_negation"}
  q=-(32767.9999)
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80000007","k_negated_bracket"}
  q=1-32767.9999
  Poke.q m,q : s$=Hex$(Peek.l(m))
  !CheckStrEq{s$,"80010007","l_one_minus"}
!EndTestCase
