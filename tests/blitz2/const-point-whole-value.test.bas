; const-point-whole-value (#1325) - a whole number written with a point
; (16777217.0, -16777217.0, 100000001.0, 33554435.0, 2147483647.0) is its
; written whole value wherever a whole value is taken from it: in a
; constant evaluation (a # constant, Dcb, an operand of the inline
; assembler, a ~ constant), in the Case of a Long Select and under a
; Long, Word or Byte destination (spec compiler/expression-types, "A whole
; number written with a point is its whole value where a whole value is
; taken").  The port took the value of the literal's 24-bit Float there
; (#c=16777217.0 was 16777218, l.l=2147483647.0 -2147483648 and "OverFlow
; Error" with overflow checking, #c=2147483646.0 "Numeric Over Flow").
; A Float destination, a Float operation and NPrint keep the Float.
; blitz2 1.95 and 2.10 refuse each such literal ("Numeric Over Flow"),
; so the test has port cells only.  A value with a point beyond the Long
; range up to 2^47-1 keeps the low 32 bits of its written value with the
; warning decwrap (#1328; "Numeric Over Flow" before): the data sources of
; const-point-whole-value.test/ compile (their values: the child
; point-beyond.bas of compiler-lone-decimal-beyond-long).
; Correct: the written whole value (a Word or Byte its low 16 or 8 bits),
; the Float controls as the Float computes them, no "OverFlow Error".
#c1=16777217.0
#c2=-16777217.0
#c3=-(16777217.0)
#c4=100000001.0
#c5=33554435.0
#c6=2147483647.0
#c7=2147483646.0
#p1=16777217.0
#cp=#p1

!TestCase{hash_constant}
  !CheckEq{#c1,16777217,"c1"}
  !CheckEq{#c2,-16777217,"c2"}
  !CheckEq{#c3,-16777217,"c3"}
  !CheckEq{#c4,100000001,"c4"}
  !CheckEq{#c5,33554435,"c5"}
  !CheckEq{#c6,2147483647,"c6"}
  !CheckEq{#c7,2147483646,"c7"}
  !CheckEq{#p1,16777217,"p1"}
  !CheckEq{#cp,16777217,"p1_in_hash"}
!EndTestCase

!TestCase{dcb_value}
  !CheckEq{Peek.l(?pw1),16777217,"pos"}
  !CheckEq{Peek.l(?pw2),-16777217,"neg"}
  !CheckEq{Peek.l(?pw3),-16777217,"neg_bracket"}
  !CheckEq{Peek.l(?pw4),100000001,"e8"}
  !CheckEq{Peek.l(?pw5),33554435,"e25"}
  !CheckEq{Peek.l(?pw6),2147483647,"max"}
  !CheckEq{Peek.l(?pw7),16777217,"p1"}
  Goto pw_end
  .pw1
  Dcb.l 1,16777217.0
  .pw2
  Dcb.l 1,-16777217.0
  .pw3
  Dcb.l 1,-(16777217.0)
  .pw4
  Dcb.l 1,100000001.0
  .pw5
  Dcb.l 1,33554435.0
  .pw6
  Dcb.l 1,2147483647.0
  .pw7
  Dcb.l 1,#p1
  .pw_end
!EndTestCase

!TestCase{assembler}
  MOVE.l #16777217.0,d0
  PutReg d0,a1.l
  MOVE.l #-16777217.0,d0
  PutReg d0,a2.l
  MOVE.l #100000001.0,d0
  PutReg d0,a4.l
  MOVE.l #33554435.0,d0
  PutReg d0,a5.l
  MOVE.l #2147483647.0,d0
  PutReg d0,a6.l
  MOVE.l #p1,d0
  PutReg d0,a7.l
  !CheckEq{a1,16777217,"pos"}
  !CheckEq{a2,-16777217,"neg"}
  !CheckEq{a4,100000001,"e8"}
  !CheckEq{a5,33554435,"e25"}
  !CheckEq{a6,2147483647,"max"}
  !CheckEq{a7,16777217,"p1"}
!EndTestCase

!TestCase{tilde}
  t1.l=~16777217.0~
  t2.l=~-16777217.0~
  t3.l=~-(16777217.0)~
  t4.l=~100000001.0~
  t5.l=~33554435.0~
  t6.l=~2147483647.0~
  t7.l=~#p1~
  !CheckEq{t1,16777217,"pos"}
  !CheckEq{t2,-16777217,"neg"}
  !CheckEq{t3,-16777217,"neg_bracket"}
  !CheckEq{t4,100000001,"e8"}
  !CheckEq{t5,33554435,"e25"}
  !CheckEq{t6,2147483647,"max"}
  !CheckEq{t7,16777217,"p1"}
!EndTestCase

; r: 1 the Case taken, 2 Default
!TestCase{case_long}
  r.w=0
  l.l=16777217
  Select l
    Case 16777217.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"pos"}
  l=16777218
  Select l
    Case 16777217.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,2,"pos_float_value"}
  l=-16777217
  Select l
    Case -16777217.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"neg"}
  Select l
    Case -(16777217.0) : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"neg_bracket"}
  l=100000001
  Select l
    Case 100000001.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"e8"}
  l=33554435
  Select l
    Case 33554435.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"e25"}
  l=2147483647
  Select l
    Case 2147483647.0 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"max"}
  l=16777217
  Select l
    Case #p1 : r=1
    Default : r=2
  End Select
  !CheckEq{r,1,"p1"}
!EndTestCase

!TestCase{long_destination}
  l1.l=16777217.0
  l2.l=-16777217.0
  l3.l=-(16777217.0)
  l4.l=100000001.0
  l5.l=33554435.0
  m.l=2147483647.0
  l7.l=#p1
  !CheckEq{l1,16777217,"pos"}
  !CheckEq{l2,-16777217,"neg"}
  !CheckEq{l3,-16777217,"neg_bracket"}
  !CheckEq{l4,100000001,"e8"}
  !CheckEq{l5,33554435,"e25"}
  !CheckEq{m,2147483647,"max"}
  !CheckEq{l7,16777217,"p1"}
!EndTestCase

; the low 16 bits of the written value
!TestCase{word_destination}
  w1.w=16777217.0
  w2.w=-16777217.0
  w3.w=-(16777217.0)
  w4.w=100000001.0
  w5.w=33554435.0
  w6.w=2147483647.0
  !CheckEq{w1,1,"pos"}
  !CheckEq{w2,-1,"neg"}
  !CheckEq{w3,-1,"neg_bracket"}
  !CheckEq{w4,-7935,"e8"}
  !CheckEq{w5,3,"e25"}
  !CheckEq{w6,-1,"max"}
!EndTestCase

; the low 8 bits of the written value
!TestCase{byte_destination}
  b1.b=16777217.0
  b2.b=-16777217.0
  b3.b=-(16777217.0)
  b4.b=100000001.0
  b5.b=33554435.0
  b6.b=2147483647.0
  !CheckEq{b1,1,"pos"}
  !CheckEq{b2,-1,"neg"}
  !CheckEq{b3,-1,"neg_bracket"}
  !CheckEq{b4,1,"e8"}
  !CheckEq{b5,3,"e25"}
  !CheckEq{b6,-1,"max"}
!EndTestCase

; #p1 is the Long constant 16777217: under a Word or Byte its low bits,
; with overflow checking "OverFlow Error", as w.w=16777217 (asserted in
; the .toml)
!TestCase{hash_word_byte}
  w7.w=#p1
  b7.b=#p1
  !CheckEq{w7,1,"word"}
  !CheckEq{b7,1,"byte"}
!EndTestCase

; the Float readings stay: a Float destination is the Float of the
; literal (the same Float as the Long's conversion), a Float addition its
; Float sum, NPrint the Float (output asserted in the .toml)
!TestCase{float_controls}
  f.f=16777217.0
  k.l=16777217
  g.f=k
  !Check{f=g,"float_destination"}
  k=1
  s.l=k+16777217.0
  !CheckEq{s,16777218,"float_addition"}
  NPrint 16777217.0
!EndTestCase
