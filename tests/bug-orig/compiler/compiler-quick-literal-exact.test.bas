; compiler-quick-literal-exact (#1250) - the value of a decimal literal
; read as a Quick.
; BUG(orig) (#1250): the literal is its FFP value (24 bits of mantissa)
; cut down to 1/65536, so a Quick literal of 128 and more can lose its low
; fraction bits or round up: 30000.3 is $75304D00, 13333.2 $34153340,
; 128.1 $0080199A, "Data.q 30000.3" $75304D00, "w.q=q+30000.3" with q=1
; $75314D00.  (32767.9999, the FFP value 32768.0: the tests of #1070 and
; literal-q48-const.)
; Correct: the written value cut down to 1/65536 (spec
; compiler/expression-types, "A constant with a point is read by its
; operands"): $75304CCC, $34153333, $00801999, $75314CCC; a Float keeps
; its FFP value.
.quick_data
  Data.q 30000.3

!TestCase{quick_literal}
  x.q=30000.3
  s$=Hex$(Peek.l(&x))
  !CheckStrEq{s$,"75304CCC","x_30000_3"}
  y.q=13333.2
  s$=Hex$(Peek.l(&y))
  !CheckStrEq{s$,"34153333","y_13333_2"}
  z.q=128.1
  s$=Hex$(Peek.l(&z))
  !CheckStrEq{s$,"00801999","z_128_1"}
  Restore quick_data
  Read d.q
  s$=Hex$(Peek.l(&d))
  !CheckStrEq{s$,"75304CCC","d_data_30000_3"}
  q.q=1
  w.q=q+30000.3
  s$=Hex$(Peek.l(&w))
  !CheckStrEq{s$,"75314CCC","w_beside_a_quick"}
  ; a Float keeps its FFP value, also converted to a Quick
  f.f=30000.3
  v.q=f
  s$=Hex$(Peek.l(&v))
  !CheckStrEq{s$,"75304D00","v_float_converted"}
!EndTestCase
