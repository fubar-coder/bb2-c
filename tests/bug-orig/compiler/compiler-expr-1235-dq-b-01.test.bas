; compiler-expr-1235-dq-b-01 (#1235) - expression matrix: open cells,
; context dq, value set B, 297 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the values of the rework's rules (EM_RULES_TSR, tools/lib/exprmatrix/
; model.c); the original's values are the declared deviations of the test.
; cells: dq-neg-l-B dq-neg-cl-B dq-not-l-B dq-not-cl-B dq-add-b-l-B
; cells: dq-add-b-cl-B dq-add-w-l-B dq-add-w-cl-B dq-add-l-b-B
; cells: dq-add-l-w-B dq-add-l-l-B dq-add-l-q-B dq-add-l-f-B
; cells: dq-add-l-cb-B dq-add-l-cw-B dq-add-l-cl-B dq-add-l-cf-B
; cells: dq-add-q-l-B dq-add-q-cl-B dq-add-f-l-B dq-add-f-cl-B
; cells: dq-add-cb-l-B dq-add-cb-cl-B dq-add-cw-l-B dq-add-cw-cl-B
; cells: dq-add-cl-b-B dq-add-cl-w-B dq-add-cl-l-B dq-add-cl-q-B
; cells: dq-add-cl-f-B dq-add-cl-cb-B dq-add-cl-cw-B dq-add-cl-cl-B
; cells: dq-add-cl-cf-B dq-add-cf-l-B dq-add-cf-cl-B dq-sub-b-l-B
; cells: dq-sub-b-cl-B dq-sub-w-l-B dq-sub-w-cl-B dq-sub-l-b-B
; cells: dq-sub-l-w-B dq-sub-l-q-B dq-sub-l-f-B dq-sub-l-cb-B
; cells: dq-sub-l-cw-B dq-sub-l-cf-B dq-sub-q-l-B dq-sub-q-cl-B
; cells: dq-sub-f-l-B dq-sub-f-cl-B dq-sub-cb-l-B dq-sub-cb-cl-B
; cells: dq-sub-cw-l-B dq-sub-cw-cl-B dq-sub-cl-b-B dq-sub-cl-w-B
; cells: dq-sub-cl-q-B dq-sub-cl-f-B dq-sub-cl-cb-B dq-sub-cl-cw-B
; cells: dq-sub-cl-cf-B dq-sub-cf-l-B dq-sub-cf-cl-B dq-mul-b-l-B
; cells: dq-mul-b-cl-B dq-mul-w-w-B dq-mul-w-l-B dq-mul-w-cw-B
; cells: dq-mul-w-cl-B dq-mul-l-b-B dq-mul-l-w-B dq-mul-l-l-B
; cells: dq-mul-l-q-B dq-mul-l-f-B dq-mul-l-cb-B dq-mul-l-cw-B
; cells: dq-mul-l-cl-B dq-mul-l-cf-B dq-mul-q-l-B dq-mul-q-cl-B
; cells: dq-mul-f-l-B dq-mul-f-cl-B dq-mul-cb-l-B dq-mul-cb-cl-B
; cells: dq-mul-cw-w-B dq-mul-cw-l-B dq-mul-cw-cw-B dq-mul-cw-cl-B
; cells: dq-mul-cl-b-B dq-mul-cl-w-B dq-mul-cl-l-B dq-mul-cl-q-B
; cells: dq-mul-cl-f-B dq-mul-cl-cb-B dq-mul-cl-cw-B dq-mul-cl-cl-B
; cells: dq-mul-cl-cf-B dq-mul-cf-l-B dq-mul-cf-cl-B dq-div-b-l-B
; cells: dq-div-b-cl-B dq-div-w-l-B dq-div-w-q-B dq-div-w-cl-B
; cells: dq-div-w-cf-B dq-div-l-b-B dq-div-l-w-B dq-div-l-q-B
; cells: dq-div-l-f-B dq-div-l-cb-B dq-div-l-cw-B dq-div-l-cl-B
; cells: dq-div-l-cf-B dq-div-q-l-B dq-div-cb-l-B dq-div-cb-cl-B
; cells: dq-div-cw-l-B dq-div-cw-q-B dq-div-cw-cl-B dq-div-cw-cf-B
; cells: dq-div-cl-b-B dq-div-cl-q-B dq-div-cl-f-B dq-div-cl-cb-B
; cells: dq-div-cl-cf-B dq-div-cf-l-B dq-mod-b-w-B dq-mod-b-l-B
; cells: dq-mod-b-q-B dq-mod-b-f-B dq-mod-b-cw-B dq-mod-b-cl-B
; cells: dq-mod-b-cf-B dq-mod-w-b-B dq-mod-w-l-B dq-mod-w-q-B
; cells: dq-mod-w-cb-B dq-mod-w-cl-B dq-mod-w-cf-B dq-mod-l-b-B
; cells: dq-mod-l-w-B dq-mod-l-q-B dq-mod-l-cb-B dq-mod-l-cw-B
; cells: dq-mod-l-cl-B dq-mod-l-cf-B dq-mod-q-b-B dq-mod-q-w-B
; cells: dq-mod-q-l-B dq-mod-q-f-B dq-mod-q-cb-B dq-mod-q-cw-B
; cells: dq-mod-q-cl-B dq-mod-f-b-B dq-mod-f-w-B dq-mod-f-l-B
; cells: dq-mod-f-q-B dq-mod-f-cb-B dq-mod-f-cw-B dq-mod-f-cl-B
; cells: dq-mod-f-cf-B dq-mod-cb-w-B dq-mod-cb-l-B dq-mod-cb-q-B
; cells: dq-mod-cb-f-B dq-mod-cb-cl-B dq-mod-cw-b-B dq-mod-cw-l-B
; cells: dq-mod-cw-q-B dq-mod-cw-cl-B dq-mod-cl-b-B dq-mod-cl-q-B
; cells: dq-mod-cl-cb-B dq-mod-cl-cf-B dq-mod-cf-b-B dq-mod-cf-w-B
; cells: dq-mod-cf-l-B dq-mod-cf-f-B dq-mod-cf-cl-B dq-pow-w-b-B
; cells: dq-pow-w-w-B dq-pow-w-l-B dq-pow-w-q-B dq-pow-w-f-B
; cells: dq-pow-w-cb-B dq-pow-w-cw-B dq-pow-w-cl-B dq-pow-w-cf-B
; cells: dq-pow-l-b-B dq-pow-l-w-B dq-pow-l-l-B dq-pow-l-q-B
; cells: dq-pow-l-f-B dq-pow-l-cb-B dq-pow-l-cw-B dq-pow-l-cl-B
; cells: dq-pow-l-cf-B dq-pow-cw-b-B dq-pow-cw-w-B dq-pow-cw-l-B
; cells: dq-pow-cw-q-B dq-pow-cw-f-B dq-pow-cw-cb-B dq-pow-cw-cw-B
; cells: dq-pow-cw-cl-B dq-pow-cw-cf-B dq-pow-cl-b-B dq-pow-cl-w-B
; cells: dq-pow-cl-l-B dq-pow-cl-q-B dq-pow-cl-f-B dq-pow-cl-cb-B
; cells: dq-pow-cl-cw-B dq-pow-cl-cl-B dq-pow-cl-cf-B dq-and-b-l-B
; cells: dq-and-b-cl-B dq-and-w-l-B dq-and-w-cl-B dq-and-l-b-B
; cells: dq-and-l-w-B dq-and-l-l-B dq-and-l-q-B dq-and-l-cb-B
; cells: dq-and-l-cw-B dq-and-l-cl-B dq-and-l-cf-B dq-and-q-l-B
; cells: dq-and-q-cl-B dq-and-cb-l-B dq-and-cb-cl-B dq-and-cw-l-B
; cells: dq-and-cw-cl-B dq-and-cl-b-B dq-and-cl-w-B dq-and-cl-l-B
; cells: dq-and-cl-q-B dq-and-cl-cb-B dq-and-cl-cw-B dq-and-cl-cl-B
; cells: dq-and-cf-l-B dq-and-cf-cl-B dq-or-l-l-B dq-or-l-cl-B
; cells: dq-or-cl-l-B dq-or-cl-cl-B dq-eor-b-l-B dq-eor-b-cl-B
; cells: dq-eor-w-l-B dq-eor-w-cl-B dq-eor-l-b-B dq-eor-l-w-B
; cells: dq-eor-l-q-B dq-eor-l-cb-B dq-eor-l-cw-B dq-eor-l-cf-B
; cells: dq-eor-q-l-B dq-eor-q-cl-B dq-eor-cb-l-B dq-eor-cb-cl-B
; cells: dq-eor-cw-l-B dq-eor-cw-cl-B dq-eor-cl-b-B dq-eor-cl-w-B
; cells: dq-eor-cl-q-B dq-eor-cl-cb-B dq-eor-cl-cw-B dq-eor-cf-l-B
; cells: dq-eor-cf-cl-B dq-lsr-l-b-B dq-lsr-l-w-B dq-lsr-l-l-B
; cells: dq-lsr-l-q-B dq-lsr-l-cb-B dq-lsr-l-cw-B dq-lsr-l-cl-B
; cells: dq-lsr-cl-b-B dq-lsr-cl-w-B dq-lsr-cl-l-B dq-lsr-cl-q-B
; cells: dq-lsr-cl-cb-B dq-lsr-cl-cw-B dq-lsr-cl-cl-B dq-asr-l-b-B
; cells: dq-asr-l-w-B dq-asr-l-l-B dq-asr-l-q-B dq-asr-l-cb-B
; cells: dq-asr-l-cw-B dq-asr-l-cl-B dq-mod-cb-cw-B dq-mod-cb-cf-B
; cells: dq-mod-cw-cb-B dq-mod-cw-cf-B dq-mod-cf-cb-B dq-mod-cf-cw-B
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
!TestCase{cells}
  vb.b=-3 : vw.w=-1000 : vl.l=-100000 : vq.q=-1.5 : vf.f=-2.5
  nb.b=3 : nw.w=3 : nl.l=3 : nq.q=3 : nf.f=3
  rq.q=0
  rq=-vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-neg-l-B"}
  rq=- -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-neg-cl-B"}
  rq=NOT vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-not-l-B"}
  rq=NOT -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-not-cl-B"}
  rq=vb + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-b-l-B"}
  rq=vb + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-b-cl-B"}
  rq=vw + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-w-l-B"}
  rq=vw + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-w-cl-B"}
  rq=vl + vb : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-b-B"}
  rq=vl + vw : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-w-B"}
  rq=vl + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-l-B"}
  rq=vl + vq : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-q-B"}
  rq=vl + vf : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-f-B"}
  rq=vl + -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-cb-B"}
  rq=vl + -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-cw-B"}
  rq=vl + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-cl-B"}
  rq=vl + -1.5 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-l-cf-B"}
  rq=vq + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-q-l-B"}
  rq=vq + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-q-cl-B"}
  rq=vf + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-f-l-B"}
  rq=vf + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-f-cl-B"}
  rq=-3 + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cb-l-B"}
  rq=-3 + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cb-cl-B"}
  rq=-1000 + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cw-l-B"}
  rq=-1000 + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cw-cl-B"}
  rq=-100000 + vb : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-b-B"}
  rq=-100000 + vw : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-w-B"}
  rq=-100000 + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-l-B"}
  rq=-100000 + vq : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-q-B"}
  rq=-100000 + vf : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-f-B"}
  rq=-100000 + -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-cb-B"}
  rq=-100000 + -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-cw-B"}
  rq=-100000 + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-cl-B"}
  rq=-100000 + -1.5 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cl-cf-B"}
  rq=-1.5 + vl : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cf-l-B"}
  rq=-1.5 + -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-add-cf-cl-B"}
  rq=vb - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-b-l-B"}
  rq=vb - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-b-cl-B"}
  rq=vw - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-w-l-B"}
  rq=vw - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-w-cl-B"}
  rq=vl - vb : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-b-B"}
  rq=vl - vw : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-w-B"}
  rq=vl - vq : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-q-B"}
  rq=vl - vf : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-f-B"}
  rq=vl - -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-cb-B"}
  rq=vl - -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-cw-B"}
  rq=vl - -1.5 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-l-cf-B"}
  rq=vq - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-q-l-B"}
  rq=vq - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-q-cl-B"}
  rq=vf - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-f-l-B"}
  rq=vf - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-f-cl-B"}
  rq=-3 - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cb-l-B"}
  rq=-3 - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cb-cl-B"}
  rq=-1000 - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cw-l-B"}
  rq=-1000 - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cw-cl-B"}
  rq=-100000 - vb : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-b-B"}
  rq=-100000 - vw : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-w-B"}
  rq=-100000 - vq : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-q-B"}
  rq=-100000 - vf : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-f-B"}
  rq=-100000 - -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-cb-B"}
  rq=-100000 - -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-cw-B"}
  rq=-100000 - -1.5 : !CheckEq{Peek.l(&rq),$80000000,"dq-sub-cl-cf-B"}
  rq=-1.5 - vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cf-l-B"}
  rq=-1.5 - -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-sub-cf-cl-B"}
  rq=vb * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-b-l-B"}
  rq=vb * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-b-cl-B"}
  rq=vw * vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-w-w-B"}
  rq=vw * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-w-l-B"}
  rq=vw * -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-w-cw-B"}
  rq=vw * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-w-cl-B"}
  rq=vl * vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-b-B"}
  rq=vl * vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-w-B"}
  rq=vl * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-l-B"}
  rq=vl * vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-q-B"}
  rq=vl * vf : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-f-B"}
  rq=vl * -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-cb-B"}
  rq=vl * -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-cw-B"}
  rq=vl * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-cl-B"}
  rq=vl * -1.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-l-cf-B"}
  rq=vq * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-q-l-B"}
  rq=vq * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-q-cl-B"}
  rq=vf * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-f-l-B"}
  rq=vf * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-f-cl-B"}
  rq=-3 * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cb-l-B"}
  rq=-3 * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cb-cl-B"}
  rq=-1000 * vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cw-w-B"}
  rq=-1000 * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cw-l-B"}
  rq=-1000 * -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cw-cw-B"}
  rq=-1000 * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cw-cl-B"}
  rq=-100000 * vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-b-B"}
  rq=-100000 * vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-w-B"}
  rq=-100000 * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-l-B"}
  rq=-100000 * vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-q-B"}
  rq=-100000 * vf : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-f-B"}
  rq=-100000 * -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-cb-B"}
  rq=-100000 * -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-cw-B"}
  rq=-100000 * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-cl-B"}
  rq=-100000 * -1.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cl-cf-B"}
  rq=-1.5 * vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cf-l-B"}
  rq=-1.5 * -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-mul-cf-cl-B"}
  rq=vb / vl : !CheckEq{Peek.l(&rq),$00000001,"dq-div-b-l-B"}
  rq=vb / -100000 : !CheckEq{Peek.l(&rq),$00000001,"dq-div-b-cl-B"}
  rq=vw / vl : !CheckEq{Peek.l(&rq),$0000028F,"dq-div-w-l-B"}
  rq=vw / vq : !CheckEq{Peek.l(&rq),$029AAAAA,"dq-div-w-q-B"}
  rq=vw / -100000 : !CheckEq{Peek.l(&rq),$0000028F,"dq-div-w-cl-B"}
  rq=vw / -1.5 : !CheckEq{Peek.l(&rq),$029AAAAA,"dq-div-w-cf-B"}
  rq=vl / vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-l-b-B"}
  rq=vl / vw : !CheckEq{Peek.l(&rq),$00640000,"dq-div-l-w-B"}
  rq=vl / vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-l-q-B"}
  rq=vl / vf : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-l-f-B"}
  rq=vl / -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-l-cb-B"}
  rq=vl / -1000 : !CheckEq{Peek.l(&rq),$00640000,"dq-div-l-cw-B"}
  rq=vl / -100000 : !CheckEq{Peek.l(&rq),$00010000,"dq-div-l-cl-B"}
  rq=vl / -1.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-l-cf-B"}
  rq=vq / vl : !CheckEq{Peek.l(&rq),$00000000,"dq-div-q-l-B"}
  rq=-3 / vl : !CheckEq{Peek.l(&rq),$00000001,"dq-div-cb-l-B"}
  rq=-3 / -100000 : !CheckEq{Peek.l(&rq),$00000001,"dq-div-cb-cl-B"}
  rq=-1000 / vl : !CheckEq{Peek.l(&rq),$0000028F,"dq-div-cw-l-B"}
  rq=-1000 / vq : !CheckEq{Peek.l(&rq),$029AAAAA,"dq-div-cw-q-B"}
  rq=-1000 / -100000 : !CheckEq{Peek.l(&rq),$0000028F,"dq-div-cw-cl-B"}
  rq=-1000 / -1.5 : !CheckEq{Peek.l(&rq),$029AAAAA,"dq-div-cw-cf-B"}
  rq=-100000 / vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-cl-b-B"}
  rq=-100000 / vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-cl-q-B"}
  rq=-100000 / vf : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-cl-f-B"}
  rq=-100000 / -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-cl-cb-B"}
  rq=-100000 / -1.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-div-cl-cf-B"}
  rq=-1.5 / vl : !CheckEq{Peek.l(&rq),$00000000,"dq-div-cf-l-B"}
  rq=vb MOD vw : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-b-w-B"}
  rq=vb MOD vl : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-b-l-B"}
  rq=vb MOD vq : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-b-q-B"}
  rq=vb MOD vf : !CheckEq{Peek.l(&rq),$FFFF8000,"dq-mod-b-f-B"}
  rq=vb MOD -1000 : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-b-cw-B"}
  rq=vb MOD -100000 : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-b-cl-B"}
  rq=vb MOD -1.5 : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-b-cf-B"}
  rq=vw MOD vb : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-w-b-B"}
  rq=vw MOD vl : !CheckEq{Peek.l(&rq),$FC180000,"dq-mod-w-l-B"}
  rq=vw MOD vq : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-w-q-B"}
  rq=vw MOD -3 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-w-cb-B"}
  rq=vw MOD -100000 : !CheckEq{Peek.l(&rq),$FC180000,"dq-mod-w-cl-B"}
  rq=vw MOD -1.5 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-w-cf-B"}
  rq=vl MOD vb : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-l-b-B"}
  rq=vl MOD vw : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-l-w-B"}
  rq=vl MOD vq : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-l-q-B"}
  rq=vl MOD -3 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-l-cb-B"}
  rq=vl MOD -1000 : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-l-cw-B"}
  rq=vl MOD -100000 : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-l-cl-B"}
  rq=vl MOD -1.5 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-l-cf-B"}
  rq=vq MOD vb : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-b-B"}
  rq=vq MOD vw : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-w-B"}
  rq=vq MOD vl : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-l-B"}
  rq=vq MOD vf : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-f-B"}
  rq=vq MOD -3 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-cb-B"}
  rq=vq MOD -1000 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-cw-B"}
  rq=vq MOD -100000 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-q-cl-B"}
  rq=vf MOD vb : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-b-B"}
  rq=vf MOD vw : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-w-B"}
  rq=vf MOD vl : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-l-B"}
  rq=vf MOD vq : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-f-q-B"}
  rq=vf MOD -3 : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-cb-B"}
  rq=vf MOD -1000 : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-cw-B"}
  rq=vf MOD -100000 : !CheckEq{Peek.l(&rq),$FFFD8000,"dq-mod-f-cl-B"}
  rq=vf MOD -1.5 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-f-cf-B"}
  rq=-3 MOD vw : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-cb-w-B"}
  rq=-3 MOD vl : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-cb-l-B"}
  rq=-3 MOD vq : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-cb-q-B"}
  rq=-3 MOD vf : !CheckEq{Peek.l(&rq),$FFFF8000,"dq-mod-cb-f-B"}
  rq=-3 MOD -100000 : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-cb-cl-B"}
  rq=-1000 MOD vb : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cw-b-B"}
  rq=-1000 MOD vl : !CheckEq{Peek.l(&rq),$FC180000,"dq-mod-cw-l-B"}
  rq=-1000 MOD vq : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cw-q-B"}
  rq=-1000 MOD -100000 : !CheckEq{Peek.l(&rq),$FC180000,"dq-mod-cw-cl-B"}
  rq=-100000 MOD vb : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cl-b-B"}
  rq=-100000 MOD vq : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cl-q-B"}
  rq=-100000 MOD -3 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cl-cb-B"}
  rq=-100000 MOD -1.5 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cl-cf-B"}
  rq=-1.5 MOD vb : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-b-B"}
  rq=-1.5 MOD vw : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-w-B"}
  rq=-1.5 MOD vl : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-l-B"}
  rq=-1.5 MOD vf : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-f-B"}
  rq=-1.5 MOD -100000 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-cl-B"}
  rq=vw ^ nb : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-b-B"}
  rq=vw ^ nw : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-w-B"}
  rq=vw ^ nl : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-l-B"}
  rq=vw ^ nq : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-q-B"}
  rq=vw ^ nf : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-f-B"}
  rq=vw ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-cb-B"}
  rq=vw ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-cw-B"}
  rq=vw ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-w-cl-B"}
  rq=vw ^ 3.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-pow-w-cf-B"}
  rq=vl ^ nb : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-b-B"}
  rq=vl ^ nw : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-w-B"}
  rq=vl ^ nl : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-l-B"}
  rq=vl ^ nq : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-q-B"}
  rq=vl ^ nf : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-f-B"}
  rq=vl ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-cb-B"}
  rq=vl ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-cw-B"}
  rq=vl ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-l-cl-B"}
  rq=vl ^ 3.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-pow-l-cf-B"}
  rq=-1000 ^ nb : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-b-B"}
  rq=-1000 ^ nw : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-w-B"}
  rq=-1000 ^ nl : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-l-B"}
  rq=-1000 ^ nq : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-q-B"}
  rq=-1000 ^ nf : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-f-B"}
  rq=-1000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-cb-B"}
  rq=-1000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-cw-B"}
  rq=-1000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cw-cl-B"}
  rq=-1000 ^ 3.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-pow-cw-cf-B"}
  rq=-100000 ^ nb : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-b-B"}
  rq=-100000 ^ nw : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-w-B"}
  rq=-100000 ^ nl : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-l-B"}
  rq=-100000 ^ nq : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-q-B"}
  rq=-100000 ^ nf : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-f-B"}
  rq=-100000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-cb-B"}
  rq=-100000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-cw-B"}
  rq=-100000 ^ 3 : !CheckEq{Peek.l(&rq),$80000000,"dq-pow-cl-cl-B"}
  rq=-100000 ^ 3.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-pow-cl-cf-B"}
  rq=vb AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-b-l-B"}
  rq=vb AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-b-cl-B"}
  rq=vw AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-w-l-B"}
  rq=vw AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-w-cl-B"}
  rq=vl AND vb : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-b-B"}
  rq=vl AND vw : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-w-B"}
  rq=vl AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-l-B"}
  rq=vl AND vq : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-q-B"}
  rq=vl AND -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-cb-B"}
  rq=vl AND -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-cw-B"}
  rq=vl AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-cl-B"}
  rq=vl AND -1.5 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-l-cf-B"}
  rq=vq AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-q-l-B"}
  rq=vq AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-q-cl-B"}
  rq=-3 AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cb-l-B"}
  rq=-3 AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cb-cl-B"}
  rq=-1000 AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cw-l-B"}
  rq=-1000 AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cw-cl-B"}
  rq=-100000 AND vb : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-b-B"}
  rq=-100000 AND vw : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-w-B"}
  rq=-100000 AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-l-B"}
  rq=-100000 AND vq : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-q-B"}
  rq=-100000 AND -3 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-cb-B"}
  rq=-100000 AND -1000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-cw-B"}
  rq=-100000 AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cl-cl-B"}
  rq=-1.5 AND vl : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cf-l-B"}
  rq=-1.5 AND -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-and-cf-cl-B"}
  rq=vl OR vl : !CheckEq{Peek.l(&rq),$80000000,"dq-or-l-l-B"}
  rq=vl OR -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-or-l-cl-B"}
  rq=-100000 OR vl : !CheckEq{Peek.l(&rq),$80000000,"dq-or-cl-l-B"}
  rq=-100000 OR -100000 : !CheckEq{Peek.l(&rq),$80000000,"dq-or-cl-cl-B"}
  rq=vb EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-b-l-B"}
  rq=vb EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-b-cl-B"}
  rq=vw EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-w-l-B"}
  rq=vw EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-w-cl-B"}
  rq=vl EOR vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-b-B"}
  rq=vl EOR vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-w-B"}
  rq=vl EOR vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-q-B"}
  rq=vl EOR -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-cb-B"}
  rq=vl EOR -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-cw-B"}
  rq=vl EOR -1.5 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-l-cf-B"}
  rq=vq EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-q-l-B"}
  rq=vq EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-q-cl-B"}
  rq=-3 EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cb-l-B"}
  rq=-3 EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cb-cl-B"}
  rq=-1000 EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cw-l-B"}
  rq=-1000 EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cw-cl-B"}
  rq=-100000 EOR vb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cl-b-B"}
  rq=-100000 EOR vw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cl-w-B"}
  rq=-100000 EOR vq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cl-q-B"}
  rq=-100000 EOR -3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cl-cb-B"}
  rq=-100000 EOR -1000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cl-cw-B"}
  rq=-1.5 EOR vl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cf-l-B"}
  rq=-1.5 EOR -100000 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-eor-cf-cl-B"}
  rq=vl LSR nb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-b-B"}
  rq=vl LSR nw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-w-B"}
  rq=vl LSR nl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-l-B"}
  rq=vl LSR nq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-q-B"}
  rq=vl LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-cb-B"}
  rq=vl LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-cw-B"}
  rq=vl LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-l-cl-B"}
  rq=-100000 LSR nb : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-b-B"}
  rq=-100000 LSR nw : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-w-B"}
  rq=-100000 LSR nl : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-l-B"}
  rq=-100000 LSR nq : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-q-B"}
  rq=-100000 LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-cb-B"}
  rq=-100000 LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-cw-B"}
  rq=-100000 LSR 3 : !CheckEq{Peek.l(&rq),$7FFFFFFF,"dq-lsr-cl-cl-B"}
  rq=vl ASR nb : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-b-B"}
  rq=vl ASR nw : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-w-B"}
  rq=vl ASR nl : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-l-B"}
  rq=vl ASR nq : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-q-B"}
  rq=vl ASR 3 : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-cb-B"}
  rq=vl ASR 3 : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-cw-B"}
  rq=vl ASR 3 : !CheckEq{Peek.l(&rq),$CF2C0000,"dq-asr-l-cl-B"}
  rq=-3 MOD -1000 : !CheckEq{Peek.l(&rq),$FFFD0000,"dq-mod-cb-cw-B"}
  rq=-3 MOD -1.5 : !CheckEq{Peek.l(&rq),$00000000,"dq-mod-cb-cf-B"}
  rq=-1000 MOD -3 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cw-cb-B"}
  rq=-1000 MOD -1.5 : !CheckEq{Peek.l(&rq),$FFFF0000,"dq-mod-cw-cf-B"}
  rq=-1.5 MOD -3 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-cb-B"}
  rq=-1.5 MOD -1000 : !CheckEq{Peek.l(&rq),$FFFE8000,"dq-mod-cf-cw-B"}
!EndTestCase
