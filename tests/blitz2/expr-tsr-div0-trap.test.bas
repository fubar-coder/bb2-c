; expr-tsr-div0-trap (#1235, type-system-rework) - the divisions and Mods
; by a run-time 0 that raise the CPU's division trap without runtime error
; checking, as in the originals (the user's decision of 2026-11-30,
; "division and Mod by a run-time 0 after review 1"; spec compiler/
; expression-types, "A division or Mod by a run-time 0"): a Byte or Word
; `/` (DIVS.W: under a Byte or Word destination or without one; under a
; Long destination a Byte or Word quotient is a Long one, as in the
; original, expr-tsr-div0-value), a Float `/` (mathffp's SPDiv), also a
; whole quotient that keeps its fraction under a Float destination, and a
; Byte, Word, Quick or 48.16 Mod.  The trap is not caught: the program
; stops in the system's "Software Failure" requester (the test
; configuration asserts it for each case: the requester, no return code,
; the case and the run do not end); expr-tsr-div0-checked is the same with
; the checking on, where the debugger reports "Division by Zero".  The
; divisions by 0 that give a value are expr-tsr-div0-value.  The original
; stops in the same cases.
; Correct: each case stops at its division.

; a Byte divisor under a Byte destination
!TestCase{byte}
  vb.b=7 : zb.b=0
  rb.b=vb/zb
  !Check{0,"after"}
!EndTestCase

; a Word divisor under a Word destination
!TestCase{word}
  vw.w=7 : zw.w=0
  rw.w=vw/zw
  !Check{0,"after"}
!EndTestCase

; a Word divisor without a destination (Print)
!TestCase{word_print}
  vw.w=7 : zw.w=0
  NPrint vw/zw
  !Check{0,"after"}
!EndTestCase

; a Float divisor
!TestCase{float}
  vf.f=1 : zf.f=0
  rf.f=vf/zf
  !Check{0,"after"}
!EndTestCase

; a whole quotient that keeps its fraction under a Float
!TestCase{whole_quotient_float}
  vw.w=7 : zw.w=0
  rf.f=vw/zw
  !Check{0,"after"}
!EndTestCase

; Mod by a Byte 0 under a Byte destination
!TestCase{mod_byte}
  vb.b=7 : zb.b=0
  rb.b=vb Mod zb
  !Check{0,"after"}
!EndTestCase

; Mod by a Word 0
!TestCase{mod_word}
  vw.w=7 : zw.w=0
  rw.w=vw Mod zw
  !Check{0,"after"}
!EndTestCase

; Mod by a Quick 0
!TestCase{mod_quick}
  vq=7.5 : zq=0
  rq.q=vq Mod zq
  !Check{0,"after"}
!EndTestCase

; a 48.16 Mod (a Long by a Quick 0) under a Quick
!TestCase{mod_wide}
  vl.l=100 : zq=0
  rq.q=vl Mod zq
  !Check{0,"after"}
!EndTestCase
