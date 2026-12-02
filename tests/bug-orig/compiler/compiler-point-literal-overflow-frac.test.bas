; compiler-point-literal-overflow-frac (#1239) - a fraction of 8388608 or more.
; The original refuses a number with a point whose fraction, its digits
; read as a whole number, is 8388608 or more ("Numeric Over Flow":
; 3.14159265, .123456789, 2.147483647e9, 1.50000000000), although the
; value is in the range of a Float.
; Correct: the literal compiles to its value rounded to the nearest Float:
; 3.14159265 and 3.1415926535 are pi's Float $C90FDB42, .123456789 is
; $FCD6EA3D, 2.147483647e9 is 2^31 ($80000060).  The typing pass reads
; the written value (spec compiler/expression-types, "A constant with a
; point is read by its operands"), as for a literal of fewer digits.
!TestCase{fraction}
  rf.f=3.14159265 : !CheckEq{Peek.l(&rf),$C90FDB42,"pi_8"}
  rf=3.1415926535 : !CheckEq{Peek.l(&rf),$C90FDB42,"pi_10"}
  rf=.123456789 : !CheckEq{Peek.l(&rf),$FCD6EA3D,"point_first"}
  rf=2.147483647e9 : !CheckEq{Peek.l(&rf),$80000060,"exponent"}
!EndTestCase

!TestCase{typing}
  q.q=0 : rq.q=0 : vq.q=0 : rl.l=0 : vl.l=0 : rf.f=0 : vf.f=0
  ; 1.50000000000 is exact in 16.16 (1.5): a Quick, as 1.5 is;
  ; 0 + 1.5 = 1.5 ($00018000); 0 - 1.5 under a Long rounded down: -2
  rq=q+1.50000000000 : vq=q+1.5
  !CheckEq{Peek.l(&rq),Peek.l(&vq),"exact_as_short"}
  !CheckEq{Peek.l(&rq),$00018000,"exact_quick"}
  rl=q-1.50000000000 : vl=q-1.5
  !CheckEq{rl,vl,"exact_long_as_short"}
  !CheckEq{rl,-2,"exact_long"}
  ; 3.14159265 is not exact: beside a Quick it is read as a Quick, its
  ; Float cut down to 1/65536: 3 + 9279/65536 ($0003243F; 0.14159265 *
  ; 65536 = 9279.4), as 3.1415926; 0 - 3.1415863 under a Long rounded
  ; down: -4; under a Float destination the sum is a Float and the
  ; literal its Float, 0 + $C90FDB42 (3.1415926 there: its Float
  ; $C90FDA42)
  rq=q+3.14159265 : vq=q+3.1415926
  !CheckEq{Peek.l(&rq),Peek.l(&vq),"beside_quick_as_short"}
  !CheckEq{Peek.l(&rq),$0003243F,"beside_quick"}
  rl=q-3.14159265 : vl=q-3.1415926
  !CheckEq{rl,vl,"beside_quick_long_as_short"}
  !CheckEq{rl,-4,"beside_quick_long"}
  rf=q+3.14159265 : vf=q+3.1415926
  !CheckEq{Peek.l(&rf),$C90FDB42,"beside_quick_float"}
  !CheckEq{Peek.l(&vf),$C90FDA42,"beside_quick_float_short"}
  ; alone under a Quick destination the Float cut down to 1/65536
  ; ($0003243F), under a Long towards zero (3), under a Float its value
  rq=3.14159265 : !CheckEq{Peek.l(&rq),$0003243F,"under_quick"}
  rl=3.14159265 : !CheckEq{rl,3,"under_long"}
  rf=3.14159265 : !CheckEq{Peek.l(&rf),$C90FDB42,"under_float"}
  ; 40000000.0 under a Quick destination: beyond the Quick range, as
  ; 4e7 (a Float constant read the original's way)
  rq=40000000.0 : vq=4e7
  !CheckEq{Peek.l(&rq),Peek.l(&vq),"beyond_quick_as_short"}
!EndTestCase
