; expr-tsr-div0-value (#1235, type-system-rework) - a division or Mod by a
; run-time 0 gives the originals' values without runtime error checking
; (the user's decision of 2026-11-30, "division and Mod by a run-time 0
; after review 1"; spec compiler/expression-types, "A division or Mod by a
; run-time 0"): a Long `/` ldivlib's largest number with the dividend's
; sign (#200: $7FFFFFFF, -$7FFFFFFF for a negative dividend), a Long or
; Float Mod the dividend, a 48.16 quotient (every `/` of Quick class) the
; largest value of the wanted type with the dividend's sign (a Quick
; $7FFFFFFF / $80000001, a Word +-32767, a Byte +-127, a Long or no wanted
; type +-$7FFFFFFF).  The program goes on.  Also the shapes of the CD's
; lines that stopped in the port's division trap before
; (reports/review1/div-trap-lines.md): LINE_TORUS1.BB2:46 `100/i` with
; i=0, AGA_FADE.BB2:47 `Step -1/speed.w` with speed 0, T-MAPPING.BB2:230
; and 273, GORNY3DLIB.BB2:1026, ZOMBIES.BB2:703.  The cases that still
; trap are expr-tsr-div0-trap.
; Correct: every check holds and the program ends.

; a Long divisor
!TestCase{long}
  vl.l=100 : zl.l=0 : rl.l=0
  rl=vl/zl
  !CheckEq{rl,$7FFFFFFF,"positive"}
  vl=-100 : rl=vl/zl
  !CheckEq{rl,-2147483647,"negative"}
  vl=0 : rl=vl/zl
  !CheckEq{rl,$7FFFFFFF,"zero"}
!EndTestCase

; a Byte and a Word quotient and a Byte Mod under a Long destination: Long
; operations (ldivlib's longdiv, modlib's domodlong), as in the original
!TestCase{narrow_long}
  vb.b=7 : zb.b=0 : vw.w=-7 : zw.w=0 : rl.l=0
  rl=vb/zb
  !CheckEq{rl,$7FFFFFFF,"byte"}
  rl=vw/zw
  !CheckEq{rl,-2147483647,"word"}
  rl=vb Mod zb
  !CheckEq{rl,7,"mod_byte"}
!EndTestCase

; a Quick divisor under a Quick destination
!TestCase{quick}
  vl.l=100 : zq.q=0 : rq.q=0
  rq=vl/zq
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"positive"}
  vq.q=-1 : rq=vq/zq
  !CheckEq{Peek.l(&rq),$80000001,"negative"}
  vq=0 : rq=vq/zq
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"zero"}
!EndTestCase

; a Quick quotient under a Word, a Byte and a Long destination
!TestCase{quick_dest}
  vl.l=100 : zq.q=0 : rw.w=0 : rb.b=0 : rl.l=0
  rw=vl/zq
  !CheckEq{rw,32767,"word"}
  rb=vl/zq
  !CheckEq{rb,127,"byte"}
  rl=vl/zq
  !CheckEq{rl,$7FFFFFFF,"long"}
  vl=-100
  rw=vl/zq
  !CheckEq{rw,-32767,"word_negative"}
  rb=vl/zq
  !CheckEq{rb,-127,"byte_negative"}
  rl=vl/zq
  !CheckEq{rl,-2147483647,"long_negative"}
!EndTestCase

; a 48.16 divisor (the product of two Quicks) under a Long
!TestCase{wide}
  vl.l=100 : qa.q=0 : qb.q=0 : rl.l=0
  rl=vl/(qa*qb)
  !CheckEq{rl,$7FFFFFFF,"value"}
!EndTestCase

; a whole quotient that keeps its fraction under a Quick
!TestCase{whole_quotient_quick}
  vw.w=7 : zw.w=0 : rq.q=0
  rq=vw/zw
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"value"}
!EndTestCase

; the inner quotient of (a/b)/c divides by 0
!TestCase{nested_left}
  vw.w=7 : zw.w=0 : cw.w=2 : rq.q=0
  rq=(vw/zw)/cw
  !CheckEq{Peek.l(&rq),$3FFFFFFF,"value"}
!EndTestCase

; the divisor quotient of a/(d/b) is 0
!TestCase{nested_right}
  vw.w=7 : zw.w=0 : bw.w=2 : rq.q=0
  rq=vw/(zw/bw)
  !CheckEq{Peek.l(&rq),$7FFFFFFF,"value"}
!EndTestCase

; Mod by a Long 0: the dividend
!TestCase{mod_long}
  vl.l=-7 : zl.l=0 : rl.l=0
  rl=vl Mod zl
  !CheckEq{rl,-7,"value"}
!EndTestCase

; Mod by a Float 0: the dividend
!TestCase{mod_float}
  vf.f=7.5 : zf.f=0 : rf.f=0
  rf=vf Mod zf
  !CheckEq{rf*2,15,"value"}
!EndTestCase

; LINE_TORUS1.BB2:46 distance(i)=100/i, its first pass
!TestCase{line_torus}
  i.q=0 : d.q=0
  d=100/i
  !CheckEq{Peek.l(&d),$7FFFFFFF,"value"}
!EndTestCase

; AGA_FADE.BB2:47 For a.q=1 To 0 Step -1/speed.w with speed 0: the step is
; -32767.99998, the body runs once (the original's step is $7FFFFFFF for
; every sign: its body runs no time)
!TestCase{for_step}
  sp.w=0 : n.l=0
  For a.q=1 To 0 Step -1/sp : n+1 : Next
  !CheckEq{n,1,"runs"}
  !CheckEq{Peek.l(&a),$80010001,"after"}
!EndTestCase

; T-MAPPING.BB2:273 x.w=160+(xs ASL 7)/(425-zs), the divisor 0
!TestCase{word_dest}
  xs.q=3 : zs.q=425 : x.w=0
  x=160+(xs ASL 7)/(425-zs)
  !CheckEq{x,-32609,"value"}
!EndTestCase

; T-MAPPING.BB2:230 xdelta=xdelta/(b-c) with b=c
!TestCase{wq_dest}
  b.w=0 : c.w=0 : xd.q=5
  xd=xd/(b-c)
  !CheckEq{Peek.l(&xd),$7FFFFFFF,"value"}
!EndTestCase

; GORNY3DLIB.BB2:1026 t.w=(fc*(lr-iw)+fc*iw)/lr with lr=0
!TestCase{narrow_fc}
  fc.q=3 : lr.w=0 : iw.w=0 : t.w=0
  t=(fc*(lr-iw)+fc*iw)/lr
  !CheckEq{t,32767,"value"}
!EndTestCase

; ZOMBIES.BB2:703 (Int(Rnd(3)+5) MOD am) with am=0: a Long Mod, the
; dividend
!TestCase{mod_int}
  am.w=0 : t2.w=0
  t2=(Int(Rnd(3)+5) MOD am)
  !Check{t2>=5 AND t2<=7,"value"}
!EndTestCase
