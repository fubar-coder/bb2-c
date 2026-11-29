; compiler-expr-1235-pq-b-01 (#1235) - expression matrix: open cells,
; context pq, value set B, 297 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the values of the rework's rules (EM_RULES_TSR, tools/lib/exprmatrix/
; model.c); the original's values are the declared deviations of the test.
; cells: pq-neg-l-B pq-neg-cl-B pq-not-l-B pq-not-cl-B pq-add-b-l-B
; cells: pq-add-b-cl-B pq-add-w-l-B pq-add-w-cl-B pq-add-l-b-B
; cells: pq-add-l-w-B pq-add-l-l-B pq-add-l-q-B pq-add-l-f-B
; cells: pq-add-l-cb-B pq-add-l-cw-B pq-add-l-cl-B pq-add-l-cf-B
; cells: pq-add-q-l-B pq-add-q-cl-B pq-add-f-l-B pq-add-f-cl-B
; cells: pq-add-cb-l-B pq-add-cb-cl-B pq-add-cw-l-B pq-add-cw-cl-B
; cells: pq-add-cl-b-B pq-add-cl-w-B pq-add-cl-l-B pq-add-cl-q-B
; cells: pq-add-cl-f-B pq-add-cl-cb-B pq-add-cl-cw-B pq-add-cl-cl-B
; cells: pq-add-cl-cf-B pq-add-cf-l-B pq-add-cf-cl-B pq-sub-b-l-B
; cells: pq-sub-b-cl-B pq-sub-w-l-B pq-sub-w-cl-B pq-sub-l-b-B
; cells: pq-sub-l-w-B pq-sub-l-q-B pq-sub-l-f-B pq-sub-l-cb-B
; cells: pq-sub-l-cw-B pq-sub-l-cf-B pq-sub-q-l-B pq-sub-q-cl-B
; cells: pq-sub-f-l-B pq-sub-f-cl-B pq-sub-cb-l-B pq-sub-cb-cl-B
; cells: pq-sub-cw-l-B pq-sub-cw-cl-B pq-sub-cl-b-B pq-sub-cl-w-B
; cells: pq-sub-cl-q-B pq-sub-cl-f-B pq-sub-cl-cb-B pq-sub-cl-cw-B
; cells: pq-sub-cl-cf-B pq-sub-cf-l-B pq-sub-cf-cl-B pq-mul-b-l-B
; cells: pq-mul-b-cl-B pq-mul-w-w-B pq-mul-w-l-B pq-mul-w-cw-B
; cells: pq-mul-w-cl-B pq-mul-l-b-B pq-mul-l-w-B pq-mul-l-l-B
; cells: pq-mul-l-q-B pq-mul-l-f-B pq-mul-l-cb-B pq-mul-l-cw-B
; cells: pq-mul-l-cl-B pq-mul-l-cf-B pq-mul-q-l-B pq-mul-q-cl-B
; cells: pq-mul-f-l-B pq-mul-f-cl-B pq-mul-cb-l-B pq-mul-cb-cl-B
; cells: pq-mul-cw-w-B pq-mul-cw-l-B pq-mul-cw-cw-B pq-mul-cw-cl-B
; cells: pq-mul-cl-b-B pq-mul-cl-w-B pq-mul-cl-l-B pq-mul-cl-q-B
; cells: pq-mul-cl-f-B pq-mul-cl-cb-B pq-mul-cl-cw-B pq-mul-cl-cl-B
; cells: pq-mul-cl-cf-B pq-mul-cf-l-B pq-mul-cf-cl-B pq-div-b-l-B
; cells: pq-div-b-cl-B pq-div-w-l-B pq-div-w-q-B pq-div-w-cl-B
; cells: pq-div-w-cf-B pq-div-l-b-B pq-div-l-w-B pq-div-l-q-B
; cells: pq-div-l-f-B pq-div-l-cb-B pq-div-l-cw-B pq-div-l-cl-B
; cells: pq-div-l-cf-B pq-div-q-l-B pq-div-cb-l-B pq-div-cb-cl-B
; cells: pq-div-cw-l-B pq-div-cw-q-B pq-div-cw-cl-B pq-div-cw-cf-B
; cells: pq-div-cl-b-B pq-div-cl-q-B pq-div-cl-f-B pq-div-cl-cb-B
; cells: pq-div-cl-cf-B pq-div-cf-l-B pq-mod-b-w-B pq-mod-b-l-B
; cells: pq-mod-b-q-B pq-mod-b-f-B pq-mod-b-cw-B pq-mod-b-cl-B
; cells: pq-mod-b-cf-B pq-mod-w-b-B pq-mod-w-l-B pq-mod-w-q-B
; cells: pq-mod-w-cb-B pq-mod-w-cl-B pq-mod-w-cf-B pq-mod-l-b-B
; cells: pq-mod-l-w-B pq-mod-l-q-B pq-mod-l-cb-B pq-mod-l-cw-B
; cells: pq-mod-l-cl-B pq-mod-l-cf-B pq-mod-q-b-B pq-mod-q-w-B
; cells: pq-mod-q-l-B pq-mod-q-f-B pq-mod-q-cb-B pq-mod-q-cw-B
; cells: pq-mod-q-cl-B pq-mod-f-b-B pq-mod-f-w-B pq-mod-f-l-B
; cells: pq-mod-f-q-B pq-mod-f-cb-B pq-mod-f-cw-B pq-mod-f-cl-B
; cells: pq-mod-f-cf-B pq-mod-cb-w-B pq-mod-cb-l-B pq-mod-cb-q-B
; cells: pq-mod-cb-f-B pq-mod-cb-cl-B pq-mod-cw-b-B pq-mod-cw-l-B
; cells: pq-mod-cw-q-B pq-mod-cw-cl-B pq-mod-cl-b-B pq-mod-cl-q-B
; cells: pq-mod-cl-cb-B pq-mod-cl-cf-B pq-mod-cf-b-B pq-mod-cf-w-B
; cells: pq-mod-cf-l-B pq-mod-cf-f-B pq-mod-cf-cl-B pq-pow-w-b-B
; cells: pq-pow-w-w-B pq-pow-w-l-B pq-pow-w-q-B pq-pow-w-f-B
; cells: pq-pow-w-cb-B pq-pow-w-cw-B pq-pow-w-cl-B pq-pow-w-cf-B
; cells: pq-pow-l-b-B pq-pow-l-w-B pq-pow-l-l-B pq-pow-l-q-B
; cells: pq-pow-l-f-B pq-pow-l-cb-B pq-pow-l-cw-B pq-pow-l-cl-B
; cells: pq-pow-l-cf-B pq-pow-cw-b-B pq-pow-cw-w-B pq-pow-cw-l-B
; cells: pq-pow-cw-q-B pq-pow-cw-f-B pq-pow-cw-cb-B pq-pow-cw-cw-B
; cells: pq-pow-cw-cl-B pq-pow-cw-cf-B pq-pow-cl-b-B pq-pow-cl-w-B
; cells: pq-pow-cl-l-B pq-pow-cl-q-B pq-pow-cl-f-B pq-pow-cl-cb-B
; cells: pq-pow-cl-cw-B pq-pow-cl-cl-B pq-pow-cl-cf-B pq-and-b-l-B
; cells: pq-and-b-cl-B pq-and-w-l-B pq-and-w-cl-B pq-and-l-b-B
; cells: pq-and-l-w-B pq-and-l-l-B pq-and-l-q-B pq-and-l-cb-B
; cells: pq-and-l-cw-B pq-and-l-cl-B pq-and-l-cf-B pq-and-q-l-B
; cells: pq-and-q-cl-B pq-and-cb-l-B pq-and-cb-cl-B pq-and-cw-l-B
; cells: pq-and-cw-cl-B pq-and-cl-b-B pq-and-cl-w-B pq-and-cl-l-B
; cells: pq-and-cl-q-B pq-and-cl-cb-B pq-and-cl-cw-B pq-and-cl-cl-B
; cells: pq-and-cf-l-B pq-and-cf-cl-B pq-or-l-l-B pq-or-l-cl-B
; cells: pq-or-cl-l-B pq-or-cl-cl-B pq-eor-b-l-B pq-eor-b-cl-B
; cells: pq-eor-w-l-B pq-eor-w-cl-B pq-eor-l-b-B pq-eor-l-w-B
; cells: pq-eor-l-q-B pq-eor-l-cb-B pq-eor-l-cw-B pq-eor-l-cf-B
; cells: pq-eor-q-l-B pq-eor-q-cl-B pq-eor-cb-l-B pq-eor-cb-cl-B
; cells: pq-eor-cw-l-B pq-eor-cw-cl-B pq-eor-cl-b-B pq-eor-cl-w-B
; cells: pq-eor-cl-q-B pq-eor-cl-cb-B pq-eor-cl-cw-B pq-eor-cf-l-B
; cells: pq-eor-cf-cl-B pq-lsr-l-b-B pq-lsr-l-w-B pq-lsr-l-l-B
; cells: pq-lsr-l-q-B pq-lsr-l-cb-B pq-lsr-l-cw-B pq-lsr-l-cl-B
; cells: pq-lsr-cl-b-B pq-lsr-cl-w-B pq-lsr-cl-l-B pq-lsr-cl-q-B
; cells: pq-lsr-cl-cb-B pq-lsr-cl-cw-B pq-lsr-cl-cl-B pq-asr-l-b-B
; cells: pq-asr-l-w-B pq-asr-l-l-B pq-asr-l-q-B pq-asr-l-cb-B
; cells: pq-asr-l-cw-B pq-asr-l-cl-B pq-mod-cb-cw-B pq-mod-cb-cf-B
; cells: pq-mod-cw-cb-B pq-mod-cw-cf-B pq-mod-cf-cb-B pq-mod-cf-cw-B
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
DEFTYPE .q gq
Statement pq{x.q}
  SHARED gq
  gq=x
End Statement
!TestCase{cells}
  vb.b=-3 : vw.w=-1000 : vl.l=-100000 : vq.q=-1.5 : vf.f=-2.5
  nb.b=3 : nw.w=3 : nl.l=3 : nq.q=3 : nf.f=3
  pq{-vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-neg-l-B"}
  pq{- -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-neg-cl-B"}
  pq{NOT vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-not-l-B"}
  pq{NOT -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-not-cl-B"}
  pq{vb + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-b-l-B"}
  pq{vb + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-b-cl-B"}
  pq{vw + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-w-l-B"}
  pq{vw + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-w-cl-B"}
  pq{vl + vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-b-B"}
  pq{vl + vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-w-B"}
  pq{vl + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-l-B"}
  pq{vl + vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-q-B"}
  pq{vl + vf} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-f-B"}
  pq{vl + -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-cb-B"}
  pq{vl + -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-cw-B"}
  pq{vl + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-cl-B"}
  pq{vl + -1.5} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-l-cf-B"}
  pq{vq + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-q-l-B"}
  pq{vq + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-q-cl-B"}
  pq{vf + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-f-l-B"}
  pq{vf + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-f-cl-B"}
  pq{-3 + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cb-l-B"}
  pq{-3 + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cb-cl-B"}
  pq{-1000 + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cw-l-B"}
  pq{-1000 + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cw-cl-B"}
  pq{-100000 + vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-b-B"}
  pq{-100000 + vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-w-B"}
  pq{-100000 + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-l-B"}
  pq{-100000 + vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-q-B"}
  pq{-100000 + vf} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-f-B"}
  pq{-100000 + -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-cb-B"}
  pq{-100000 + -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-cw-B"}
  pq{-100000 + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-cl-B"}
  pq{-100000 + -1.5} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cl-cf-B"}
  pq{-1.5 + vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cf-l-B"}
  pq{-1.5 + -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-add-cf-cl-B"}
  pq{vb - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-b-l-B"}
  pq{vb - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-b-cl-B"}
  pq{vw - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-w-l-B"}
  pq{vw - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-w-cl-B"}
  pq{vl - vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-b-B"}
  pq{vl - vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-w-B"}
  pq{vl - vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-q-B"}
  pq{vl - vf} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-f-B"}
  pq{vl - -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-cb-B"}
  pq{vl - -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-cw-B"}
  pq{vl - -1.5} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-l-cf-B"}
  pq{vq - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-q-l-B"}
  pq{vq - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-q-cl-B"}
  pq{vf - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-f-l-B"}
  pq{vf - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-f-cl-B"}
  pq{-3 - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cb-l-B"}
  pq{-3 - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cb-cl-B"}
  pq{-1000 - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cw-l-B"}
  pq{-1000 - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cw-cl-B"}
  pq{-100000 - vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-b-B"}
  pq{-100000 - vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-w-B"}
  pq{-100000 - vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-q-B"}
  pq{-100000 - vf} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-f-B"}
  pq{-100000 - -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-cb-B"}
  pq{-100000 - -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-cw-B"}
  pq{-100000 - -1.5} : !CheckEq{Peek.l(&gq),$80000000,"pq-sub-cl-cf-B"}
  pq{-1.5 - vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cf-l-B"}
  pq{-1.5 - -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-sub-cf-cl-B"}
  pq{vb * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-b-l-B"}
  pq{vb * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-b-cl-B"}
  pq{vw * vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-w-w-B"}
  pq{vw * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-w-l-B"}
  pq{vw * -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-w-cw-B"}
  pq{vw * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-w-cl-B"}
  pq{vl * vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-b-B"}
  pq{vl * vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-w-B"}
  pq{vl * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-l-B"}
  pq{vl * vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-q-B"}
  pq{vl * vf} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-f-B"}
  pq{vl * -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-cb-B"}
  pq{vl * -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-cw-B"}
  pq{vl * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-cl-B"}
  pq{vl * -1.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-l-cf-B"}
  pq{vq * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-q-l-B"}
  pq{vq * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-q-cl-B"}
  pq{vf * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-f-l-B"}
  pq{vf * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-f-cl-B"}
  pq{-3 * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cb-l-B"}
  pq{-3 * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cb-cl-B"}
  pq{-1000 * vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cw-w-B"}
  pq{-1000 * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cw-l-B"}
  pq{-1000 * -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cw-cw-B"}
  pq{-1000 * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cw-cl-B"}
  pq{-100000 * vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-b-B"}
  pq{-100000 * vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-w-B"}
  pq{-100000 * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-l-B"}
  pq{-100000 * vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-q-B"}
  pq{-100000 * vf} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-f-B"}
  pq{-100000 * -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-cb-B"}
  pq{-100000 * -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-cw-B"}
  pq{-100000 * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-cl-B"}
  pq{-100000 * -1.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cl-cf-B"}
  pq{-1.5 * vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cf-l-B"}
  pq{-1.5 * -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-mul-cf-cl-B"}
  pq{vb / vl} : !CheckEq{Peek.l(&gq),$00000001,"pq-div-b-l-B"}
  pq{vb / -100000} : !CheckEq{Peek.l(&gq),$00000001,"pq-div-b-cl-B"}
  pq{vw / vl} : !CheckEq{Peek.l(&gq),$0000028F,"pq-div-w-l-B"}
  pq{vw / vq} : !CheckEq{Peek.l(&gq),$029AAAAA,"pq-div-w-q-B"}
  pq{vw / -100000} : !CheckEq{Peek.l(&gq),$0000028F,"pq-div-w-cl-B"}
  pq{vw / -1.5} : !CheckEq{Peek.l(&gq),$029AAAAA,"pq-div-w-cf-B"}
  pq{vl / vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-l-b-B"}
  pq{vl / vw} : !CheckEq{Peek.l(&gq),$00640000,"pq-div-l-w-B"}
  pq{vl / vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-l-q-B"}
  pq{vl / vf} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-l-f-B"}
  pq{vl / -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-l-cb-B"}
  pq{vl / -1000} : !CheckEq{Peek.l(&gq),$00640000,"pq-div-l-cw-B"}
  pq{vl / -100000} : !CheckEq{Peek.l(&gq),$00010000,"pq-div-l-cl-B"}
  pq{vl / -1.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-l-cf-B"}
  pq{vq / vl} : !CheckEq{Peek.l(&gq),$00000000,"pq-div-q-l-B"}
  pq{-3 / vl} : !CheckEq{Peek.l(&gq),$00000001,"pq-div-cb-l-B"}
  pq{-3 / -100000} : !CheckEq{Peek.l(&gq),$00000001,"pq-div-cb-cl-B"}
  pq{-1000 / vl} : !CheckEq{Peek.l(&gq),$0000028F,"pq-div-cw-l-B"}
  pq{-1000 / vq} : !CheckEq{Peek.l(&gq),$029AAAAA,"pq-div-cw-q-B"}
  pq{-1000 / -100000} : !CheckEq{Peek.l(&gq),$0000028F,"pq-div-cw-cl-B"}
  pq{-1000 / -1.5} : !CheckEq{Peek.l(&gq),$029AAAAA,"pq-div-cw-cf-B"}
  pq{-100000 / vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-cl-b-B"}
  pq{-100000 / vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-cl-q-B"}
  pq{-100000 / vf} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-cl-f-B"}
  pq{-100000 / -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-cl-cb-B"}
  pq{-100000 / -1.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-div-cl-cf-B"}
  pq{-1.5 / vl} : !CheckEq{Peek.l(&gq),$00000000,"pq-div-cf-l-B"}
  pq{vb MOD vw} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-b-w-B"}
  pq{vb MOD vl} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-b-l-B"}
  pq{vb MOD vq} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-b-q-B"}
  pq{vb MOD vf} : !CheckEq{Peek.l(&gq),$FFFF8000,"pq-mod-b-f-B"}
  pq{vb MOD -1000} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-b-cw-B"}
  pq{vb MOD -100000} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-b-cl-B"}
  pq{vb MOD -1.5} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-b-cf-B"}
  pq{vw MOD vb} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-w-b-B"}
  pq{vw MOD vl} : !CheckEq{Peek.l(&gq),$FC180000,"pq-mod-w-l-B"}
  pq{vw MOD vq} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-w-q-B"}
  pq{vw MOD -3} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-w-cb-B"}
  pq{vw MOD -100000} : !CheckEq{Peek.l(&gq),$FC180000,"pq-mod-w-cl-B"}
  pq{vw MOD -1.5} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-w-cf-B"}
  pq{vl MOD vb} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-l-b-B"}
  pq{vl MOD vw} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-l-w-B"}
  pq{vl MOD vq} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-l-q-B"}
  pq{vl MOD -3} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-l-cb-B"}
  pq{vl MOD -1000} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-l-cw-B"}
  pq{vl MOD -100000} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-l-cl-B"}
  pq{vl MOD -1.5} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-l-cf-B"}
  pq{vq MOD vb} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-b-B"}
  pq{vq MOD vw} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-w-B"}
  pq{vq MOD vl} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-l-B"}
  pq{vq MOD vf} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-f-B"}
  pq{vq MOD -3} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-cb-B"}
  pq{vq MOD -1000} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-cw-B"}
  pq{vq MOD -100000} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-q-cl-B"}
  pq{vf MOD vb} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-b-B"}
  pq{vf MOD vw} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-w-B"}
  pq{vf MOD vl} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-l-B"}
  pq{vf MOD vq} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-f-q-B"}
  pq{vf MOD -3} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-cb-B"}
  pq{vf MOD -1000} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-cw-B"}
  pq{vf MOD -100000} : !CheckEq{Peek.l(&gq),$FFFD8000,"pq-mod-f-cl-B"}
  pq{vf MOD -1.5} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-f-cf-B"}
  pq{-3 MOD vw} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-cb-w-B"}
  pq{-3 MOD vl} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-cb-l-B"}
  pq{-3 MOD vq} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-cb-q-B"}
  pq{-3 MOD vf} : !CheckEq{Peek.l(&gq),$FFFF8000,"pq-mod-cb-f-B"}
  pq{-3 MOD -100000} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-cb-cl-B"}
  pq{-1000 MOD vb} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cw-b-B"}
  pq{-1000 MOD vl} : !CheckEq{Peek.l(&gq),$FC180000,"pq-mod-cw-l-B"}
  pq{-1000 MOD vq} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cw-q-B"}
  pq{-1000 MOD -100000} : !CheckEq{Peek.l(&gq),$FC180000,"pq-mod-cw-cl-B"}
  pq{-100000 MOD vb} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cl-b-B"}
  pq{-100000 MOD vq} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cl-q-B"}
  pq{-100000 MOD -3} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cl-cb-B"}
  pq{-100000 MOD -1.5} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cl-cf-B"}
  pq{-1.5 MOD vb} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-b-B"}
  pq{-1.5 MOD vw} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-w-B"}
  pq{-1.5 MOD vl} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-l-B"}
  pq{-1.5 MOD vf} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-f-B"}
  pq{-1.5 MOD -100000} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-cl-B"}
  pq{vw ^ nb} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-b-B"}
  pq{vw ^ nw} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-w-B"}
  pq{vw ^ nl} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-l-B"}
  pq{vw ^ nq} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-q-B"}
  pq{vw ^ nf} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-f-B"}
  pq{vw ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-cb-B"}
  pq{vw ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-cw-B"}
  pq{vw ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-w-cl-B"}
  pq{vw ^ 3.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-pow-w-cf-B"}
  pq{vl ^ nb} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-b-B"}
  pq{vl ^ nw} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-w-B"}
  pq{vl ^ nl} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-l-B"}
  pq{vl ^ nq} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-q-B"}
  pq{vl ^ nf} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-f-B"}
  pq{vl ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-cb-B"}
  pq{vl ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-cw-B"}
  pq{vl ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-l-cl-B"}
  pq{vl ^ 3.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-pow-l-cf-B"}
  pq{-1000 ^ nb} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-b-B"}
  pq{-1000 ^ nw} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-w-B"}
  pq{-1000 ^ nl} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-l-B"}
  pq{-1000 ^ nq} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-q-B"}
  pq{-1000 ^ nf} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-f-B"}
  pq{-1000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-cb-B"}
  pq{-1000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-cw-B"}
  pq{-1000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cw-cl-B"}
  pq{-1000 ^ 3.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-pow-cw-cf-B"}
  pq{-100000 ^ nb} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-b-B"}
  pq{-100000 ^ nw} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-w-B"}
  pq{-100000 ^ nl} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-l-B"}
  pq{-100000 ^ nq} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-q-B"}
  pq{-100000 ^ nf} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-f-B"}
  pq{-100000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-cb-B"}
  pq{-100000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-cw-B"}
  pq{-100000 ^ 3} : !CheckEq{Peek.l(&gq),$80000000,"pq-pow-cl-cl-B"}
  pq{-100000 ^ 3.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-pow-cl-cf-B"}
  pq{vb AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-b-l-B"}
  pq{vb AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-b-cl-B"}
  pq{vw AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-w-l-B"}
  pq{vw AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-w-cl-B"}
  pq{vl AND vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-b-B"}
  pq{vl AND vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-w-B"}
  pq{vl AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-l-B"}
  pq{vl AND vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-q-B"}
  pq{vl AND -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-cb-B"}
  pq{vl AND -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-cw-B"}
  pq{vl AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-cl-B"}
  pq{vl AND -1.5} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-l-cf-B"}
  pq{vq AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-q-l-B"}
  pq{vq AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-q-cl-B"}
  pq{-3 AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cb-l-B"}
  pq{-3 AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cb-cl-B"}
  pq{-1000 AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cw-l-B"}
  pq{-1000 AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cw-cl-B"}
  pq{-100000 AND vb} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-b-B"}
  pq{-100000 AND vw} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-w-B"}
  pq{-100000 AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-l-B"}
  pq{-100000 AND vq} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-q-B"}
  pq{-100000 AND -3} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-cb-B"}
  pq{-100000 AND -1000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-cw-B"}
  pq{-100000 AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cl-cl-B"}
  pq{-1.5 AND vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cf-l-B"}
  pq{-1.5 AND -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-and-cf-cl-B"}
  pq{vl OR vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-or-l-l-B"}
  pq{vl OR -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-or-l-cl-B"}
  pq{-100000 OR vl} : !CheckEq{Peek.l(&gq),$80000000,"pq-or-cl-l-B"}
  pq{-100000 OR -100000} : !CheckEq{Peek.l(&gq),$80000000,"pq-or-cl-cl-B"}
  pq{vb EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-b-l-B"}
  pq{vb EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-b-cl-B"}
  pq{vw EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-w-l-B"}
  pq{vw EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-w-cl-B"}
  pq{vl EOR vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-b-B"}
  pq{vl EOR vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-w-B"}
  pq{vl EOR vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-q-B"}
  pq{vl EOR -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-cb-B"}
  pq{vl EOR -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-cw-B"}
  pq{vl EOR -1.5} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-l-cf-B"}
  pq{vq EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-q-l-B"}
  pq{vq EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-q-cl-B"}
  pq{-3 EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cb-l-B"}
  pq{-3 EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cb-cl-B"}
  pq{-1000 EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cw-l-B"}
  pq{-1000 EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cw-cl-B"}
  pq{-100000 EOR vb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cl-b-B"}
  pq{-100000 EOR vw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cl-w-B"}
  pq{-100000 EOR vq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cl-q-B"}
  pq{-100000 EOR -3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cl-cb-B"}
  pq{-100000 EOR -1000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cl-cw-B"}
  pq{-1.5 EOR vl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cf-l-B"}
  pq{-1.5 EOR -100000} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-eor-cf-cl-B"}
  pq{vl LSR nb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-b-B"}
  pq{vl LSR nw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-w-B"}
  pq{vl LSR nl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-l-B"}
  pq{vl LSR nq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-q-B"}
  pq{vl LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-cb-B"}
  pq{vl LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-cw-B"}
  pq{vl LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-l-cl-B"}
  pq{-100000 LSR nb} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-b-B"}
  pq{-100000 LSR nw} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-w-B"}
  pq{-100000 LSR nl} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-l-B"}
  pq{-100000 LSR nq} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-q-B"}
  pq{-100000 LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-cb-B"}
  pq{-100000 LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-cw-B"}
  pq{-100000 LSR 3} : !CheckEq{Peek.l(&gq),$7FFFFFFF,"pq-lsr-cl-cl-B"}
  pq{vl ASR nb} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-b-B"}
  pq{vl ASR nw} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-w-B"}
  pq{vl ASR nl} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-l-B"}
  pq{vl ASR nq} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-q-B"}
  pq{vl ASR 3} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-cb-B"}
  pq{vl ASR 3} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-cw-B"}
  pq{vl ASR 3} : !CheckEq{Peek.l(&gq),$CF2C0000,"pq-asr-l-cl-B"}
  pq{-3 MOD -1000} : !CheckEq{Peek.l(&gq),$FFFD0000,"pq-mod-cb-cw-B"}
  pq{-3 MOD -1.5} : !CheckEq{Peek.l(&gq),$00000000,"pq-mod-cb-cf-B"}
  pq{-1000 MOD -3} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cw-cb-B"}
  pq{-1000 MOD -1.5} : !CheckEq{Peek.l(&gq),$FFFF0000,"pq-mod-cw-cf-B"}
  pq{-1.5 MOD -3} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-cb-B"}
  pq{-1.5 MOD -1000} : !CheckEq{Peek.l(&gq),$FFFE8000,"pq-mod-cf-cw-B"}
!EndTestCase
