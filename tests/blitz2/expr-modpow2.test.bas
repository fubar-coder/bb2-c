; expr-modpow2 - a Mod by a constant power of two (OpenSpec change
; perf-fastpaths, task 2.3; spec compiler/fast-paths, "Mod by a constant
; power of two"): blitz2 computes it without a division (andi, for a
; negative divisor neg/andi/neg), in the type the Mod is computed in.
; Every value equals the same Mod by a variable divisor of the same value
; (modlib, the inline DIVU or q16mod), and the spec's scenarios their
; exact values: the floor Mod, whose result takes the divisor's sign.
; Each type with divisors 2^k and -2^k at the ends of its range, the
; dividends 0, +-1, the type's limits and values around multiples of the
; divisor; a Quick also by 2^-k.  Peek.b(x) Mod 256 keeps its value (a
; Byte Mod a Word: in Word).
; Correct: every check passes.
DEFTYPE .l

!TestCase{scenarios}
  l.l=-7 : l2.l=7 : w1.w=-1 : q.q=-0.5 : q2.q=1.3 : v.q=0.25
  r1.l=l Mod 4
  !CheckEq{r1,1,"long_positive"}
  r2.l=l2 Mod -4
  !CheckEq{r2,-1,"long_negative"}
  w.w=w1 Mod 16
  !CheckEq{w,15,"word"}
  x.q=q Mod 16
  !CheckQEq{x,15.5,"quick"}
  y.q=q2 Mod 0.25
  y2.q=q2 Mod v
  !CheckEq{Peek.l(&y),Peek.l(&y2),"quick_fraction"}
  !CheckEq{Peek.l(&y),$0CCC,"quick_fraction_bits"}
  bb.b=-1 : pw.w=0
  pw=Peek.b(&bb) Mod 256
  !CheckEq{pw,255,"peek_byte"}
!EndTestCase

; a Long: the constant form against the variable form
!TestCase{long}
  bad.l=0 : al.l=0 : cl.l=0 : el.l=0
  Restore datal
  For i=0 To 15
    Read al
    cl=al Mod 1 : el=1 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod 2 : el=2 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod 16 : el=16 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod 256 : el=256 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod 65536 : el=65536 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod 1073741824 : el=1073741824 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod -1 : el=-1 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod -4 : el=-4 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod -256 : el=-256 : If cl<>al Mod el Then bad=bad+1
    cl=al Mod -1073741824 : el=-1073741824 : If cl<>al Mod el Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

; a Word (a Word Mod a Byte or Word constant)
!TestCase{word}
  bad.l=0 : aw.w=0 : cw.w=0 : ew.w=0
  Restore dataw
  For i=0 To 15
    Read aw
    cw=aw Mod 1 : ew=1 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod 2 : ew=2 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod 16 : ew=16 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod 256 : ew=256 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod 16384 : ew=16384 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod -1 : ew=-1 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod -16 : ew=-16 : If cw<>aw Mod ew Then bad=bad+1
    cw=aw Mod -32768 : ew=-32768 : If cw<>aw Mod ew Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

; a Byte
!TestCase{byte}
  bad.l=0 : ab.b=0 : cb.b=0 : eb.b=0
  Restore datab
  For i=0 To 15
    Read ab
    cb=ab Mod 1 : eb=1 : If cb<>ab Mod eb Then bad=bad+1
    cb=ab Mod 2 : eb=2 : If cb<>ab Mod eb Then bad=bad+1
    cb=ab Mod 16 : eb=16 : If cb<>ab Mod eb Then bad=bad+1
    cb=ab Mod 64 : eb=64 : If cb<>ab Mod eb Then bad=bad+1
    cb=ab Mod -2 : eb=-2 : If cb<>ab Mod eb Then bad=bad+1
    cb=ab Mod -128 : eb=-128 : If cb<>ab Mod eb Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

; a Quick by 2^k, -2^k and 2^-k
!TestCase{quick}
  bad.l=0 : aq.q=0 : cq.q=0 : eqq.q=0
  Restore dataq
  For i=0 To 15
    Read aq
    cq=aq Mod 1 : eqq=1 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod 16 : eqq=16 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod 16384 : eqq=16384 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod -2 : eqq=-2 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod -16384 : eqq=-16384 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod 0.5 : eqq=0.5 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod 0.0625 : eqq=0.0625 : If cq<>aq Mod eqq Then bad=bad+1
    cq=aq Mod -0.25 : eqq=-0.25 : If cq<>aq Mod eqq Then bad=bad+1
  Next
  !CheckEq{bad,0,"differences"}
!EndTestCase

.datal
Data.l 0,1,-1,2147483647,$80000000,-2147483647,7,-7,255,-256,65535,-65537,1073741823,-1073741825,123456789,-987654321
.dataw
Data.w 0,1,-1,32767,-32768,-32767,7,-7,255,-256,16383,-16385,1000,-1000,12345,-12345
.datab
Data.b 0,1,-1,127,-128,-127,7,-7,63,-64,15,-17,100,-100,33,-33
.dataq
Data.q 0,1,-1,32767.5,-32768,-32767.75,7.25,-7.25,255.5,-256.125,16383.9,-16384.1,0.3,-0.3,1000.0625,-1000.0625
