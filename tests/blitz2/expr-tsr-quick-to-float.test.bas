; expr-tsr-quick-to-float (type-system-rework, review 2 option F) - a Quick
; converted to a Float (floatquicklib's qutofl, $D300) is the Float the
; original's way through mathffp gives: the magnitude's whole part with
; SPFlt, its fraction with SPFlt and SPDiv by 65536, both added with
; SPAdd, the sign bit set for a negative Quick.  qutofl normalises the 32
; bits itself and rounds them half up to the 24 bits of the mantissa (no
; mathffp call), but cuts where no fraction bit reaches the mantissa (SPAdd
; gives the larger operand where the exponents differ by 24 or more:
; $01000001 is 256.0); here its bits are compared with that sum computed by
; the ROM's mathffp of the machine (the axis machine: Kickstart 3.1 and
; 1.3), for edge values, the exact halves (an even and an odd mantissa)
; and the carry into the next exponent at every bit length from 25 to
; 31, and pseudo random values.  The host test libs_qutofl compares the
; two ways for all 2^32 Quick values.
DEFTYPE .l

; refbits{q}: the bits of the Float of the Quick with the bits q, the
; original's way (the sign of -$80000000 read as 32768.0)
Function.l refbits{q.l}
  m.l=q : sg.l=0
  If q<0 Then m=-q : sg=$80
  hi.l=(m LSR 16) AND $FFFF : lo.l=m AND $FFFF
  fi.f=hi : fr.f=lo : fr=fr/65536 : r.f=fi+fr
  Function Return Peek.l(&r) OR sg
End Function

; newbits{q}: the bits of the Float of the Quick with the bits q, the
; conversion of the compiled code (qutofl)
Function.l newbits{q.l}
  qv.q=0 : Poke.l &qv,q
  f.f=qv
  Function Return Peek.l(&f)
End Function

; check{q}: one input; nbad counts the differences, fbad keeps the first
; one
Statement check{q.l}
  Shared nbad,fbad
  If newbits{q}<>refbits{q}
    If nbad=0 Then fbad=q
    nbad+1
  EndIf
End Statement

!TestCase{edges}
  nbad=0 : fbad=0
  Dim ev.l(20)
  ev(0)=1 : ev(1)=2 : ev(2)=3 : ev(3)=$FF : ev(4)=$100 : ev(5)=$FFFF
  ev(6)=$10000 : ev(7)=$10001 : ev(8)=$18000 : ev(9)=$FFFFFF
  ev(10)=$1000000 : ev(11)=$1FFFFFF : ev(12)=$1FFFFFE : ev(13)=$12345678
  ev(14)=$7FFF0000 : ev(15)=$7FFF8000 : ev(16)=$4000 : ev(17)=$C000
  ev(18)=$8000 : ev(19)=$1000001 : ev(20)=$1000080
  For k.l=0 To 20
    check{ev(k)} : check{-ev(k)}
  Next
  !CheckEq{nbad,0,"differences"}
  !CheckEq{fbad,0,"first"}
  !CheckEq{newbits{0},0,"zero"}
  !CheckEq{newbits{$80000000},$800000D0,"minimum"}
  !CheckEq{newbits{$C8000},$C8000044,"twelve_and_a_half"}
!EndTestCase

; the exact halves and the carry at every bit length n from 25 to 31 of
; the magnitude (the dropped bits 10..0 with the mantissa even and odd,
; all bits ones) and near the largest magnitudes
!TestCase{rounding}
  nbad=0 : fbad=0
  For n.l=25 To 31
    t.l=1 LSL (n-1) : h.l=1 LSL (n-25) : u.l=1 LSL (n-24)
    check{t+h} : check{-(t+h)}
    check{t+h+u} : check{-(t+h+u)}
    check{t+h-1} : check{t+h+1}
    check{t+t-1} : check{-(t+t-1)}
    check{t+t-h} : check{t+t-h-1}
  Next
  check{$7FFFFFFF} : check{$80000001} : check{$7FFFFF80} : check{$7FFFFF7F}
  !CheckEq{nbad,0,"differences"}
  !CheckEq{fbad,0,"first"}
!EndTestCase

; pseudo random values (fixed seed) of every magnitude
!TestCase{random}
  nbad=0 : fbad=0
  s.l=12345
  For i.l=1 To 3000
    s=s*1103515245+12345
    v.l=s
    If i AND 1 Then v=v ASR (i AND 31)
    check{v}
  Next
  !CheckEq{nbad,0,"differences"}
  !CheckEq{fbad,0,"first"}
!EndTestCase

