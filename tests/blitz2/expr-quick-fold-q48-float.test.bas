; expr-quick-fold-q48-float - the test of the T_FLOAT branch's p5q48 path
; of p5encode: a constant fold of Quick class converted to a Float takes
; its 48.16 value as its variable form converts it (q48tof, #1289), also
; from 2^47/d on, where the product n*65536 of the Quick-class value n/d
; overflows (0.5+2147483776.0000152587890625 is (2^47+2^23+2^15+1)/65536).
; p5q48 gives the exact 48.16 value there (d divides 65536); before, such
; a value was the exact value rounded once to the nearest Float, which
; rounds half-up on the same whole-part bit as q48tof: the FFP values are
; the same either way. f.f is read as Peek.l(&f): $80000160 is 2^31+256
; (2^31+128.5 rounded up), $80000060 2^31, $8000006F 2^47, $800000F0
; -2^47. blitz2 1.95 and 2.10 refuse a literal with a point whose whole
; part is 8388608 or more, so the test runs in the port only. The controls
; (whole values, 48.16 values below 2^63) never overflowed.

!TestCase{float}
  f.f=0.5+2147483776.0000152587890625
  !CheckEq{Peek.l(&f),$80000160,"add"}
  f=-(0.5+2147483776.0000152587890625)
  !CheckEq{Peek.l(&f),$800001E0,"negated"}
  f=(0.5+2147483776.0000152587890625)*1
  !CheckEq{Peek.l(&f),$80000160,"times_one"}
  f=0.5+2147483776.5
  !CheckEq{Peek.l(&f),$80000160,"control_half"}
  f=0.5+2147483904.0000152587890625
  !CheckEq{Peek.l(&f),$80000160,"add_256"}
  f=0.5+2147483648.0000152587890625
  !CheckEq{Peek.l(&f),$80000060,"add_2_31"}
  f=0.25+70368744177664.25
  !CheckEq{Peek.l(&f),$8000006F,"add_2_46"}
  f=0.5+70368744177664.5
  !CheckEq{Peek.l(&f),$8000006F,"add_2_46_half"}
  f=-(0.25+140737488355327.25)
  !CheckEq{Peek.l(&f),$800000F0,"negated_2_47"}
  f=32767.5*32767.5*32767.5+0.5
  !CheckEq{Peek.l(&f),$FFFD006D,"product"}
  f=1.0000152587890625 LSL 31
  !CheckEq{Peek.l(&f),$80008060,"control_shift"}
!EndTestCase

!TestCase{printed}
  NPrint 0.5+2147483776.0000152587890625
  NPrint 0.5+2147483904.0000152587890625
  NPrint 0.25+70368744177664.25
  If 0.5+2147483776.0000152587890625>2147483776 Then NPrint "gt" Else NPrint "le"
!EndTestCase
