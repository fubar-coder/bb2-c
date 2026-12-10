; const-fold-fallback-quick - a Quick-class operand of the fallback (#1359,
; spec compiler/expression-types, "A constant beyond the exact arithmetic
; is still folded"): U, 0.12345678*0.12345678*0.12345678, is a Float-class
; fold whose exact decimal value leaves 64 bits, so U*q is computed in FFP,
; the Quick-class operand q converted to a Float as its variable form
; converts it (qutofl: its 16.16 value rounded to the 24 bits of the
; mantissa, up from the midpoint, cut where the midpoint is a fraction bit
; and no fraction bit is in the mantissa).  An operand from 256 on was
; refused ("Illegal Operator for Type"), only a 16.16 value below 2^24 was
; converted.  The operands: shifts of literals (1.5 LSL 8, 1.5 LSL 20,
; 130.5 LSL 1) and Quick-class folds with more than 24 significant bits,
; positive and negative, up to the limits of the Quick range;
; 16384+1.0/1024 and 256+1.0/65536 are midpoints that are cut (SPFlt of
; their 16.16 values would round them up), 16384+5.0/1024 one that is
; rounded up, 32767+65535.0/65536 rounds up to 32768.  (A lone literal
; with a point under a Float operation is of Float class, its nearest
; Float: 16384.0009765625 would not be such an operand.)
; A bug of the port's extension, not of the original: blitz2 1.95 refuses
; these lines with "Numeric Over Flow" (#1342's measurement of U*(1.5 LSL
; 8)), so the test runs on the port only.
; Correct: each constant form gives the bits of its variable form.

!TestCase{shifted}
  f1.f=0.12345678*0.12345678*0.12345678*(1.5 LSL 8)
  f2.f=0.12345678*0.12345678*0.12345678*(1.5 LSL 20)
  f3.f=0.12345678*0.12345678*0.12345678*(130.5 LSL 1)
  a.f=0.12345678 : q.q=1.5 : r.q=130.5
  v1.f=a*a*a*(q LSL 8)
  v2.f=a*a*a*(q LSL 20)
  v3.f=a*a*a*(r LSL 1)
  !CheckEq{Peek.l(&f1),Peek.l(&v1),"f1"}
  !CheckEq{Peek.l(&f2),Peek.l(&v2),"f2"}
  !CheckEq{Peek.l(&f3),Peek.l(&v3),"f3"}
  !CheckEq{Peek.l(&f1),$B8F9EE40,"f1 value"}
!EndTestCase

!TestCase{rounded}
  f4.f=0.12345678*0.12345678*0.12345678*(16384+1.0/1024)
  f5.f=0.12345678*0.12345678*0.12345678*(16384+5.0/1024)
  f6.f=0.12345678*0.12345678*0.12345678*(256+1.0/65536)
  f7.f=0.12345678*0.12345678*0.12345678*(32767+65535.0/65536)
  a.f=0.12345678 : w.q=16384 : x.q=256 : y.q=32767
  v4.f=a*a*a*(w+1.0/1024)
  v5.f=a*a*a*(w+5.0/1024)
  v6.f=a*a*a*(x+1.0/65536)
  v7.f=a*a*a*(y+65535.0/65536)
  !CheckEq{Peek.l(&f4),Peek.l(&v4),"f4"}
  !CheckEq{Peek.l(&f5),Peek.l(&v5),"f5"}
  !CheckEq{Peek.l(&f6),Peek.l(&v6),"f6"}
  !CheckEq{Peek.l(&f7),Peek.l(&v7),"f7"}
!EndTestCase

!TestCase{rounded_negative}
  f8.f=0.12345678*0.12345678*0.12345678*-(16384+1.0/1024)
  f9.f=0.12345678*0.12345678*0.12345678*-(16384+5.0/1024)
  f10.f=0.12345678*0.12345678*0.12345678*-(32767+65535.0/65536)
  f11.f=0.12345678*0.12345678*0.12345678*(-32767-1.0/2)
  a.f=0.12345678 : w.q=16384 : y.q=32767
  v8.f=a*a*a*-(w+1.0/1024)
  v9.f=a*a*a*-(w+5.0/1024)
  v10.f=a*a*a*-(y+65535.0/65536)
  v11.f=a*a*a*(-y-1.0/2)
  !CheckEq{Peek.l(&f8),Peek.l(&v8),"f8"}
  !CheckEq{Peek.l(&f9),Peek.l(&v9),"f9"}
  !CheckEq{Peek.l(&f10),Peek.l(&v10),"f10"}
  !CheckEq{Peek.l(&f11),Peek.l(&v11),"f11"}
!EndTestCase

!TestCase{quick_values}
  ; the Quick's Float itself, beside U-U: the cut midpoints and the
  ; rounding up, by their bits
  f12.f=(16384+1.0/1024)+(0.12345678*0.12345678*0.12345678-0.12345678*0.12345678*0.12345678)
  f13.f=(256+1.0/65536)+(0.12345678*0.12345678*0.12345678-0.12345678*0.12345678*0.12345678)
  f14.f=(16384+5.0/1024)+(0.12345678*0.12345678*0.12345678-0.12345678*0.12345678*0.12345678)
  f15.f=(32767+65535.0/65536)+(0.12345678*0.12345678*0.12345678-0.12345678*0.12345678*0.12345678)
  !CheckEq{Peek.l(&f12),$8000004F,"f12 value"}
  !CheckEq{Peek.l(&f13),$80000049,"f13 value"}
  !CheckEq{Peek.l(&f14),$8000034F,"f14 value"}
  !CheckEq{Peek.l(&f15),$80000050,"f15 value"}
!EndTestCase
