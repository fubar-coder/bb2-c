; expr-tsr-shift-top-const (#1352) - a constant left shift of Quick class at
; the top under a Quick destination whose value is beyond the Quick range
; is folded at compile time to the low 32 bits of its 16.16 form, the value
; of the variable form (spec compiler/expression-types, "A left shift at
; the top under a Quick destination wraps"; the user's decision of
; 2026-12-10, "A constant left shift at the top under a Quick destination:
; fold it"; the warning shiftwrap: tests/blitz2/compiler-cli, warn_shift).
; The port read it as a Float and converted it at run time (floattoquick):
; the values were the same, but with runtime error and overflow checking on
; the conversion stopped with "OverFlow Error", which the variable form and
; blitz2 1.95 and 2.10 do not.
; Correct: the values computed by hand (20000.5*4 = 80002: 80002-65536 =
; 14466; 1.5*32768 = 49152: -16384; -253.5*256 = -64896: 640; 0.75*131072
; = 98304: -32768; -200.25*512 = -102528: 28544; 1.5*2^47 and 0.5*2^47:
; 0, their 16.16 bits beyond 32), each equal to the variable form; in every
; cell (runtime error and overflow checking on and off) without an error.
!TestCase{folded}
  qa=20000.5 : qb=1.5 : qc=1.5-$FF : qd=0.75 : qe=0.5-200.75
  xq.q=20000.5 LSL 2
  !CheckQEq{xq,14466,"lsl_2"}
  vq.q=qa LSL 2
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"lsl_2_as_variable"}
  xq=1.5 LSL 15
  !CheckQEq{xq,-16384,"lsl_15"}
  vq=qb LSL 15
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"lsl_15_as_variable"}
  xq=(1.5-$FF) ASL 8
  !CheckQEq{xq,640,"asl_negative"}
  vq=qc ASL 8
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"asl_negative_as_variable"}
  xq=0.75 LSL 17
  !CheckQEq{xq,-32768,"lsl_17"}
  vq=qd LSL 17
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"lsl_17_as_variable"}
  xq=(0.5-200.75) ASL 9
  !CheckQEq{xq,28544,"asl_9"}
  vq=qe ASL 9
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"asl_9_as_variable"}
  xq=1.5 LSL 47
  !CheckQEq{xq,0,"lsl_47"}
  vq=qb LSL 47
  !CheckEq{Peek.l(&xq),Peek.l(&vq),"lsl_47_as_variable"}
  xq=0.5 LSL 47
  !CheckQEq{xq,0,"half_lsl_47"}
!EndTestCase
