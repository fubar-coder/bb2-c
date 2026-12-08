; compiler-expr-1235-pf-a-now-01 (#1235) - expression matrix: named
; cells, context pf, value set A, 456 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the source compiles and each cell has the value of the rework's rules
; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the original refuses a cell of
; it (Illegal Operator for Type), so nothing runs: the declared deviations.
; cells: pf-not-b-A pf-not-w-A pf-not-l-A pf-not-q-A pf-not-cb-A
; cells: pf-not-cw-A pf-not-cl-A pf-not-cf-A pf-and-b-b-A pf-and-b-w-A
; cells: pf-and-b-l-A pf-and-b-q-A pf-and-b-cb-A pf-and-b-cw-A
; cells: pf-and-b-cl-A pf-and-b-cf-A pf-and-w-b-A pf-and-w-w-A
; cells: pf-and-w-l-A pf-and-w-q-A pf-and-w-cb-A pf-and-w-cw-A
; cells: pf-and-w-cl-A pf-and-w-cf-A pf-and-l-b-A pf-and-l-w-A
; cells: pf-and-l-l-A pf-and-l-q-A pf-and-l-cb-A pf-and-l-cw-A
; cells: pf-and-l-cl-A pf-and-l-cf-A pf-and-q-b-A pf-and-q-w-A
; cells: pf-and-q-l-A pf-and-q-q-A pf-and-q-cb-A pf-and-q-cw-A
; cells: pf-and-q-cl-A pf-and-q-cf-A pf-and-cb-b-A pf-and-cb-w-A
; cells: pf-and-cb-l-A pf-and-cb-q-A pf-and-cb-cb-A pf-and-cb-cw-A
; cells: pf-and-cb-cl-A pf-and-cb-cf-A pf-and-cw-b-A pf-and-cw-w-A
; cells: pf-and-cw-l-A pf-and-cw-q-A pf-and-cw-cb-A pf-and-cw-cw-A
; cells: pf-and-cw-cl-A pf-and-cw-cf-A pf-and-cl-b-A pf-and-cl-w-A
; cells: pf-and-cl-l-A pf-and-cl-q-A pf-and-cl-cb-A pf-and-cl-cw-A
; cells: pf-and-cl-cl-A pf-and-cl-cf-A pf-and-cf-b-A pf-and-cf-w-A
; cells: pf-and-cf-l-A pf-and-cf-q-A pf-and-cf-cb-A pf-and-cf-cw-A
; cells: pf-and-cf-cl-A pf-and-cf-cf-A pf-or-b-b-A pf-or-b-w-A
; cells: pf-or-b-l-A pf-or-b-q-A pf-or-b-cb-A pf-or-b-cw-A pf-or-b-cl-A
; cells: pf-or-b-cf-A pf-or-w-b-A pf-or-w-w-A pf-or-w-l-A pf-or-w-q-A
; cells: pf-or-w-cb-A pf-or-w-cw-A pf-or-w-cl-A pf-or-w-cf-A pf-or-l-b-A
; cells: pf-or-l-w-A pf-or-l-l-A pf-or-l-q-A pf-or-l-cb-A pf-or-l-cw-A
; cells: pf-or-l-cl-A pf-or-l-cf-A pf-or-q-b-A pf-or-q-w-A pf-or-q-l-A
; cells: pf-or-q-q-A pf-or-q-cb-A pf-or-q-cw-A pf-or-q-cl-A pf-or-q-cf-A
; cells: pf-or-cb-b-A pf-or-cb-w-A pf-or-cb-l-A pf-or-cb-q-A
; cells: pf-or-cb-cb-A pf-or-cb-cw-A pf-or-cb-cl-A pf-or-cb-cf-A
; cells: pf-or-cw-b-A pf-or-cw-w-A pf-or-cw-l-A pf-or-cw-q-A
; cells: pf-or-cw-cb-A pf-or-cw-cw-A pf-or-cw-cl-A pf-or-cw-cf-A
; cells: pf-or-cl-b-A pf-or-cl-w-A pf-or-cl-l-A pf-or-cl-q-A
; cells: pf-or-cl-cb-A pf-or-cl-cw-A pf-or-cl-cl-A pf-or-cl-cf-A
; cells: pf-or-cf-b-A pf-or-cf-w-A pf-or-cf-l-A pf-or-cf-q-A
; cells: pf-or-cf-cb-A pf-or-cf-cw-A pf-or-cf-cl-A pf-or-cf-cf-A
; cells: pf-eor-b-b-A pf-eor-b-w-A pf-eor-b-l-A pf-eor-b-q-A
; cells: pf-eor-b-cb-A pf-eor-b-cw-A pf-eor-b-cl-A pf-eor-b-cf-A
; cells: pf-eor-w-b-A pf-eor-w-w-A pf-eor-w-l-A pf-eor-w-q-A
; cells: pf-eor-w-cb-A pf-eor-w-cw-A pf-eor-w-cl-A pf-eor-w-cf-A
; cells: pf-eor-l-b-A pf-eor-l-w-A pf-eor-l-l-A pf-eor-l-q-A
; cells: pf-eor-l-cb-A pf-eor-l-cw-A pf-eor-l-cl-A pf-eor-l-cf-A
; cells: pf-eor-q-b-A pf-eor-q-w-A pf-eor-q-l-A pf-eor-q-q-A
; cells: pf-eor-q-cb-A pf-eor-q-cw-A pf-eor-q-cl-A pf-eor-q-cf-A
; cells: pf-eor-cb-b-A pf-eor-cb-w-A pf-eor-cb-l-A pf-eor-cb-q-A
; cells: pf-eor-cb-cb-A pf-eor-cb-cw-A pf-eor-cb-cl-A pf-eor-cb-cf-A
; cells: pf-eor-cw-b-A pf-eor-cw-w-A pf-eor-cw-l-A pf-eor-cw-q-A
; cells: pf-eor-cw-cb-A pf-eor-cw-cw-A pf-eor-cw-cl-A pf-eor-cw-cf-A
; cells: pf-eor-cl-b-A pf-eor-cl-w-A pf-eor-cl-l-A pf-eor-cl-q-A
; cells: pf-eor-cl-cb-A pf-eor-cl-cw-A pf-eor-cl-cl-A pf-eor-cl-cf-A
; cells: pf-eor-cf-b-A pf-eor-cf-w-A pf-eor-cf-l-A pf-eor-cf-q-A
; cells: pf-eor-cf-cb-A pf-eor-cf-cw-A pf-eor-cf-cl-A pf-eor-cf-cf-A
; cells: pf-lsl-b-b-A pf-lsl-b-w-A pf-lsl-b-l-A pf-lsl-b-q-A
; cells: pf-lsl-b-cb-A pf-lsl-b-cw-A pf-lsl-b-cl-A pf-lsl-b-cf-A
; cells: pf-lsl-w-b-A pf-lsl-w-w-A pf-lsl-w-l-A pf-lsl-w-q-A
; cells: pf-lsl-w-cb-A pf-lsl-w-cw-A pf-lsl-w-cl-A pf-lsl-w-cf-A
; cells: pf-lsl-l-b-A pf-lsl-l-w-A pf-lsl-l-l-A pf-lsl-l-q-A
; cells: pf-lsl-l-cb-A pf-lsl-l-cw-A pf-lsl-l-cl-A pf-lsl-l-cf-A
; cells: pf-lsl-q-b-A pf-lsl-q-w-A pf-lsl-q-l-A pf-lsl-q-q-A
; cells: pf-lsl-q-cb-A pf-lsl-q-cw-A pf-lsl-q-cl-A pf-lsl-q-cf-A
; cells: pf-lsl-cb-b-A pf-lsl-cb-w-A pf-lsl-cb-l-A pf-lsl-cb-q-A
; cells: pf-lsl-cb-cb-A pf-lsl-cb-cw-A pf-lsl-cb-cl-A pf-lsl-cb-cf-A
; cells: pf-lsl-cw-b-A pf-lsl-cw-w-A pf-lsl-cw-l-A pf-lsl-cw-q-A
; cells: pf-lsl-cw-cb-A pf-lsl-cw-cw-A pf-lsl-cw-cl-A pf-lsl-cw-cf-A
; cells: pf-lsl-cl-b-A pf-lsl-cl-w-A pf-lsl-cl-l-A pf-lsl-cl-q-A
; cells: pf-lsl-cl-cb-A pf-lsl-cl-cw-A pf-lsl-cl-cl-A pf-lsl-cl-cf-A
; cells: pf-lsl-cf-b-A pf-lsl-cf-w-A pf-lsl-cf-l-A pf-lsl-cf-q-A
; cells: pf-lsl-cf-cb-A pf-lsl-cf-cw-A pf-lsl-cf-cl-A pf-lsl-cf-cf-A
; cells: pf-lsr-b-b-A pf-lsr-b-w-A pf-lsr-b-l-A pf-lsr-b-q-A
; cells: pf-lsr-b-cb-A pf-lsr-b-cw-A pf-lsr-b-cl-A pf-lsr-b-cf-A
; cells: pf-lsr-w-b-A pf-lsr-w-w-A pf-lsr-w-l-A pf-lsr-w-q-A
; cells: pf-lsr-w-cb-A pf-lsr-w-cw-A pf-lsr-w-cl-A pf-lsr-w-cf-A
; cells: pf-lsr-l-b-A pf-lsr-l-w-A pf-lsr-l-l-A pf-lsr-l-q-A
; cells: pf-lsr-l-cb-A pf-lsr-l-cw-A pf-lsr-l-cl-A pf-lsr-l-cf-A
; cells: pf-lsr-q-b-A pf-lsr-q-w-A pf-lsr-q-l-A pf-lsr-q-q-A
; cells: pf-lsr-q-cb-A pf-lsr-q-cw-A pf-lsr-q-cl-A pf-lsr-q-cf-A
; cells: pf-lsr-cb-b-A pf-lsr-cb-w-A pf-lsr-cb-l-A pf-lsr-cb-q-A
; cells: pf-lsr-cb-cb-A pf-lsr-cb-cw-A pf-lsr-cb-cl-A pf-lsr-cb-cf-A
; cells: pf-lsr-cw-b-A pf-lsr-cw-w-A pf-lsr-cw-l-A pf-lsr-cw-q-A
; cells: pf-lsr-cw-cb-A pf-lsr-cw-cw-A pf-lsr-cw-cl-A pf-lsr-cw-cf-A
; cells: pf-lsr-cl-b-A pf-lsr-cl-w-A pf-lsr-cl-l-A pf-lsr-cl-q-A
; cells: pf-lsr-cl-cb-A pf-lsr-cl-cw-A pf-lsr-cl-cl-A pf-lsr-cl-cf-A
; cells: pf-lsr-cf-b-A pf-lsr-cf-w-A pf-lsr-cf-l-A pf-lsr-cf-q-A
; cells: pf-lsr-cf-cb-A pf-lsr-cf-cw-A pf-lsr-cf-cl-A pf-lsr-cf-cf-A
; cells: pf-asl-b-b-A pf-asl-b-w-A pf-asl-b-l-A pf-asl-b-q-A
; cells: pf-asl-b-cb-A pf-asl-b-cw-A pf-asl-b-cl-A pf-asl-b-cf-A
; cells: pf-asl-w-b-A pf-asl-w-w-A pf-asl-w-l-A pf-asl-w-q-A
; cells: pf-asl-w-cb-A pf-asl-w-cw-A pf-asl-w-cl-A pf-asl-w-cf-A
; cells: pf-asl-l-b-A pf-asl-l-w-A pf-asl-l-l-A pf-asl-l-q-A
; cells: pf-asl-l-cb-A pf-asl-l-cw-A pf-asl-l-cl-A pf-asl-l-cf-A
; cells: pf-asl-q-b-A pf-asl-q-w-A pf-asl-q-l-A pf-asl-q-q-A
; cells: pf-asl-q-cb-A pf-asl-q-cw-A pf-asl-q-cl-A pf-asl-q-cf-A
; cells: pf-asl-cb-b-A pf-asl-cb-w-A pf-asl-cb-l-A pf-asl-cb-q-A
; cells: pf-asl-cb-cb-A pf-asl-cb-cw-A pf-asl-cb-cl-A pf-asl-cb-cf-A
; cells: pf-asl-cw-b-A pf-asl-cw-w-A pf-asl-cw-l-A pf-asl-cw-q-A
; cells: pf-asl-cw-cb-A pf-asl-cw-cw-A pf-asl-cw-cl-A pf-asl-cw-cf-A
; cells: pf-asl-cl-b-A pf-asl-cl-w-A pf-asl-cl-l-A pf-asl-cl-q-A
; cells: pf-asl-cl-cb-A pf-asl-cl-cw-A pf-asl-cl-cl-A pf-asl-cl-cf-A
; cells: pf-asl-cf-b-A pf-asl-cf-w-A pf-asl-cf-l-A pf-asl-cf-q-A
; cells: pf-asl-cf-cb-A pf-asl-cf-cw-A pf-asl-cf-cl-A pf-asl-cf-cf-A
; cells: pf-asr-b-b-A pf-asr-b-w-A pf-asr-b-l-A pf-asr-b-q-A
; cells: pf-asr-b-cb-A pf-asr-b-cw-A pf-asr-b-cl-A pf-asr-b-cf-A
; cells: pf-asr-w-b-A pf-asr-w-w-A pf-asr-w-l-A pf-asr-w-q-A
; cells: pf-asr-w-cb-A pf-asr-w-cw-A pf-asr-w-cl-A pf-asr-w-cf-A
; cells: pf-asr-l-b-A pf-asr-l-w-A pf-asr-l-l-A pf-asr-l-q-A
; cells: pf-asr-l-cb-A pf-asr-l-cw-A pf-asr-l-cl-A pf-asr-l-cf-A
; cells: pf-asr-q-b-A pf-asr-q-w-A pf-asr-q-l-A pf-asr-q-q-A
; cells: pf-asr-q-cb-A pf-asr-q-cw-A pf-asr-q-cl-A pf-asr-q-cf-A
; cells: pf-asr-cb-b-A pf-asr-cb-w-A pf-asr-cb-l-A pf-asr-cb-q-A
; cells: pf-asr-cb-cb-A pf-asr-cb-cw-A pf-asr-cb-cl-A pf-asr-cb-cf-A
; cells: pf-asr-cw-b-A pf-asr-cw-w-A pf-asr-cw-l-A pf-asr-cw-q-A
; cells: pf-asr-cw-cb-A pf-asr-cw-cw-A pf-asr-cw-cl-A pf-asr-cw-cf-A
; cells: pf-asr-cl-b-A pf-asr-cl-w-A pf-asr-cl-l-A pf-asr-cl-q-A
; cells: pf-asr-cl-cb-A pf-asr-cl-cw-A pf-asr-cl-cl-A pf-asr-cl-cf-A
; cells: pf-asr-cf-b-A pf-asr-cf-w-A pf-asr-cf-l-A pf-asr-cf-q-A
; cells: pf-asr-cf-cb-A pf-asr-cf-cw-A pf-asr-cf-cl-A pf-asr-cf-cf-A
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
DEFTYPE .f gf
Statement pf{x.f}
  SHARED gf
  gf=x
End Statement
!TestCase{cells}
  vb.b=3 : vw.w=1000 : vl.l=100000 : vq.q=1.5
  nb.b=2 : nw.w=2 : nl.l=2 : nq.q=2
  pf{NOT vb} : !CheckEq{Peek.l(&gf),$800000C3,"pf-not-b-A"}
  pf{NOT vw} : !CheckEq{Peek.l(&gf),$FA4000CA,"pf-not-w-A"}
  pf{NOT vl} : !CheckEq{Peek.l(&gf),$C35080D1,"pf-not-l-A"}
  pf{NOT vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-not-q-A"}
  pf{NOT 3} : !CheckEq{Peek.l(&gf),$800000C3,"pf-not-cb-A"}
  pf{NOT 1000} : !CheckEq{Peek.l(&gf),$FA4000CA,"pf-not-cw-A"}
  pf{NOT 100000} : !CheckEq{Peek.l(&gf),$C35080D1,"pf-not-cl-A"}
  pf{NOT 1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-not-cf-A"}
  pf{vb AND vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-and-b-b-A"}
  pf{vb AND vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-b-w-A"}
  pf{vb AND vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-b-l-A"}
  pf{vb AND vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-b-q-A"}
  pf{vb AND 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-and-b-cb-A"}
  pf{vb AND 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-b-cw-A"}
  pf{vb AND 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-b-cl-A"}
  pf{vb AND 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-b-cf-A"}
  pf{vw AND vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-w-b-A"}
  pf{vw AND vw} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-and-w-w-A"}
  pf{vw AND vl} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-w-l-A"}
  pf{vw AND vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-w-q-A"}
  pf{vw AND 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-w-cb-A"}
  pf{vw AND 1000} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-and-w-cw-A"}
  pf{vw AND 100000} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-w-cl-A"}
  pf{vw AND 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-w-cf-A"}
  pf{vl AND vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-l-b-A"}
  pf{vl AND vw} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-l-w-A"}
  pf{vl AND vl} : !CheckEq{Peek.l(&gf),$C3500051,"pf-and-l-l-A"}
  pf{vl AND vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-l-q-A"}
  pf{vl AND 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-l-cb-A"}
  pf{vl AND 1000} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-l-cw-A"}
  pf{vl AND 100000} : !CheckEq{Peek.l(&gf),$C3500051,"pf-and-l-cl-A"}
  pf{vl AND 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-l-cf-A"}
  pf{vq AND vb} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-q-b-A"}
  pf{vq AND vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-q-w-A"}
  pf{vq AND vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-q-l-A"}
  pf{vq AND vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-q-q-A"}
  pf{vq AND 3} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-q-cb-A"}
  pf{vq AND 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-q-cw-A"}
  pf{vq AND 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-q-cl-A"}
  pf{vq AND 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-q-cf-A"}
  pf{3 AND vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-and-cb-b-A"}
  pf{3 AND vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cb-w-A"}
  pf{3 AND vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cb-l-A"}
  pf{3 AND vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cb-q-A"}
  pf{3 AND 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-and-cb-cb-A"}
  pf{3 AND 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cb-cw-A"}
  pf{3 AND 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cb-cl-A"}
  pf{3 AND 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cb-cf-A"}
  pf{1000 AND vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cw-b-A"}
  pf{1000 AND vw} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-and-cw-w-A"}
  pf{1000 AND vl} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-cw-l-A"}
  pf{1000 AND vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cw-q-A"}
  pf{1000 AND 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cw-cb-A"}
  pf{1000 AND 1000} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-and-cw-cw-A"}
  pf{1000 AND 100000} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-cw-cl-A"}
  pf{1000 AND 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cw-cf-A"}
  pf{100000 AND vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cl-b-A"}
  pf{100000 AND vw} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-cl-w-A"}
  pf{100000 AND vl} : !CheckEq{Peek.l(&gf),$C3500051,"pf-and-cl-l-A"}
  pf{100000 AND vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cl-q-A"}
  pf{100000 AND 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cl-cb-A"}
  pf{100000 AND 1000} : !CheckEq{Peek.l(&gf),$A800004A,"pf-and-cl-cw-A"}
  pf{100000 AND 100000} : !CheckEq{Peek.l(&gf),$C3500051,"pf-and-cl-cl-A"}
  pf{100000 AND 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cl-cf-A"}
  pf{1.5 AND vb} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cf-b-A"}
  pf{1.5 AND vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cf-w-A"}
  pf{1.5 AND vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cf-l-A"}
  pf{1.5 AND vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cf-q-A"}
  pf{1.5 AND 3} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cf-cb-A"}
  pf{1.5 AND 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cf-cw-A"}
  pf{1.5 AND 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-and-cf-cl-A"}
  pf{1.5 AND 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-and-cf-cf-A"}
  pf{vb OR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-b-b-A"}
  pf{vb OR vw} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-b-w-A"}
  pf{vb OR vl} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-b-l-A"}
  pf{vb OR vq} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-b-q-A"}
  pf{vb OR 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-b-cb-A"}
  pf{vb OR 1000} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-b-cw-A"}
  pf{vb OR 100000} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-b-cl-A"}
  pf{vb OR 1.5} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-b-cf-A"}
  pf{vw OR vb} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-w-b-A"}
  pf{vw OR vw} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-or-w-w-A"}
  pf{vw OR vl} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-w-l-A"}
  pf{vw OR vq} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-w-q-A"}
  pf{vw OR 3} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-w-cb-A"}
  pf{vw OR 1000} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-or-w-cw-A"}
  pf{vw OR 100000} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-w-cl-A"}
  pf{vw OR 1.5} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-w-cf-A"}
  pf{vl OR vb} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-l-b-A"}
  pf{vl OR vw} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-l-w-A"}
  pf{vl OR vl} : !CheckEq{Peek.l(&gf),$C3500051,"pf-or-l-l-A"}
  pf{vl OR vq} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-l-q-A"}
  pf{vl OR 3} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-l-cb-A"}
  pf{vl OR 1000} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-l-cw-A"}
  pf{vl OR 100000} : !CheckEq{Peek.l(&gf),$C3500051,"pf-or-l-cl-A"}
  pf{vl OR 1.5} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-l-cf-A"}
  pf{vq OR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-q-b-A"}
  pf{vq OR vw} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-q-w-A"}
  pf{vq OR vl} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-q-l-A"}
  pf{vq OR vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-or-q-q-A"}
  pf{vq OR 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-q-cb-A"}
  pf{vq OR 1000} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-q-cw-A"}
  pf{vq OR 100000} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-q-cl-A"}
  pf{vq OR 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-or-q-cf-A"}
  pf{3 OR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cb-b-A"}
  pf{3 OR vw} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-cb-w-A"}
  pf{3 OR vl} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-cb-l-A"}
  pf{3 OR vq} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cb-q-A"}
  pf{3 OR 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cb-cb-A"}
  pf{3 OR 1000} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-cb-cw-A"}
  pf{3 OR 100000} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-cb-cl-A"}
  pf{3 OR 1.5} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cb-cf-A"}
  pf{1000 OR vb} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-cw-b-A"}
  pf{1000 OR vw} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-or-cw-w-A"}
  pf{1000 OR vl} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-cw-l-A"}
  pf{1000 OR vq} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-cw-q-A"}
  pf{1000 OR 3} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-or-cw-cb-A"}
  pf{1000 OR 1000} : !CheckEq{Peek.l(&gf),$FA00004A,"pf-or-cw-cw-A"}
  pf{1000 OR 100000} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-cw-cl-A"}
  pf{1000 OR 1.5} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-cw-cf-A"}
  pf{100000 OR vb} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-cl-b-A"}
  pf{100000 OR vw} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-cl-w-A"}
  pf{100000 OR vl} : !CheckEq{Peek.l(&gf),$C3500051,"pf-or-cl-l-A"}
  pf{100000 OR vq} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-cl-q-A"}
  pf{100000 OR 3} : !CheckEq{Peek.l(&gf),$C3518051,"pf-or-cl-cb-A"}
  pf{100000 OR 1000} : !CheckEq{Peek.l(&gf),$C3F40051,"pf-or-cl-cw-A"}
  pf{100000 OR 100000} : !CheckEq{Peek.l(&gf),$C3500051,"pf-or-cl-cl-A"}
  pf{100000 OR 1.5} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-cl-cf-A"}
  pf{1.5 OR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cf-b-A"}
  pf{1.5 OR vw} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-cf-w-A"}
  pf{1.5 OR vl} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-cf-l-A"}
  pf{1.5 OR vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-or-cf-q-A"}
  pf{1.5 OR 3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-or-cf-cb-A"}
  pf{1.5 OR 1000} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-or-cf-cw-A"}
  pf{1.5 OR 100000} : !CheckEq{Peek.l(&gf),$C3508051,"pf-or-cf-cl-A"}
  pf{1.5 OR 1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-or-cf-cf-A"}
  pf{vb EOR vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-b-b-A"}
  pf{vb EOR vw} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-b-w-A"}
  pf{vb EOR vl} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-b-l-A"}
  pf{vb EOR vq} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-b-q-A"}
  pf{vb EOR 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-b-cb-A"}
  pf{vb EOR 1000} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-b-cw-A"}
  pf{vb EOR 100000} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-b-cl-A"}
  pf{vb EOR 1.5} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-b-cf-A"}
  pf{vw EOR vb} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-w-b-A"}
  pf{vw EOR vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-w-w-A"}
  pf{vw EOR vl} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-w-l-A"}
  pf{vw EOR vq} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-w-q-A"}
  pf{vw EOR 3} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-w-cb-A"}
  pf{vw EOR 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-w-cw-A"}
  pf{vw EOR 100000} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-w-cl-A"}
  pf{vw EOR 1.5} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-w-cf-A"}
  pf{vl EOR vb} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-l-b-A"}
  pf{vl EOR vw} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-l-w-A"}
  pf{vl EOR vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-l-l-A"}
  pf{vl EOR vq} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-l-q-A"}
  pf{vl EOR 3} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-l-cb-A"}
  pf{vl EOR 1000} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-l-cw-A"}
  pf{vl EOR 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-l-cl-A"}
  pf{vl EOR 1.5} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-l-cf-A"}
  pf{vq EOR vb} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-q-b-A"}
  pf{vq EOR vw} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-q-w-A"}
  pf{vq EOR vl} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-q-l-A"}
  pf{vq EOR vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-q-q-A"}
  pf{vq EOR 3} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-q-cb-A"}
  pf{vq EOR 1000} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-q-cw-A"}
  pf{vq EOR 100000} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-q-cl-A"}
  pf{vq EOR 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-q-cf-A"}
  pf{3 EOR vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cb-b-A"}
  pf{3 EOR vw} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-cb-w-A"}
  pf{3 EOR vl} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-cb-l-A"}
  pf{3 EOR vq} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-cb-q-A"}
  pf{3 EOR 3} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cb-cb-A"}
  pf{3 EOR 1000} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-cb-cw-A"}
  pf{3 EOR 100000} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-cb-cl-A"}
  pf{3 EOR 1.5} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-cb-cf-A"}
  pf{1000 EOR vb} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-cw-b-A"}
  pf{1000 EOR vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cw-w-A"}
  pf{1000 EOR vl} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-cw-l-A"}
  pf{1000 EOR vq} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-cw-q-A"}
  pf{1000 EOR 3} : !CheckEq{Peek.l(&gf),$FAC0004A,"pf-eor-cw-cb-A"}
  pf{1000 EOR 1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cw-cw-A"}
  pf{1000 EOR 100000} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-cw-cl-A"}
  pf{1000 EOR 1.5} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-cw-cf-A"}
  pf{100000 EOR vb} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-cl-b-A"}
  pf{100000 EOR vw} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-cl-w-A"}
  pf{100000 EOR vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cl-l-A"}
  pf{100000 EOR vq} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-cl-q-A"}
  pf{100000 EOR 3} : !CheckEq{Peek.l(&gf),$C3518051,"pf-eor-cl-cb-A"}
  pf{100000 EOR 1000} : !CheckEq{Peek.l(&gf),$C2A40051,"pf-eor-cl-cw-A"}
  pf{100000 EOR 100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cl-cl-A"}
  pf{100000 EOR 1.5} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-cl-cf-A"}
  pf{1.5 EOR vb} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-cf-b-A"}
  pf{1.5 EOR vw} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-cf-w-A"}
  pf{1.5 EOR vl} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-cf-l-A"}
  pf{1.5 EOR vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cf-q-A"}
  pf{1.5 EOR 3} : !CheckEq{Peek.l(&gf),$80000042,"pf-eor-cf-cb-A"}
  pf{1.5 EOR 1000} : !CheckEq{Peek.l(&gf),$FA40004A,"pf-eor-cf-cw-A"}
  pf{1.5 EOR 100000} : !CheckEq{Peek.l(&gf),$C3508051,"pf-eor-cf-cl-A"}
  pf{1.5 EOR 1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cf-cf-A"}
  pf{vb LSL nb} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-b-A"}
  pf{vb LSL nw} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-w-A"}
  pf{vb LSL nl} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-l-A"}
  pf{vb LSL nq} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-q-A"}
  pf{vb LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-cb-A"}
  pf{vb LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-cw-A"}
  pf{vb LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-cl-A"}
  pf{vb LSL 2.5} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-b-cf-A"}
  pf{vw LSL nb} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-b-A"}
  pf{vw LSL nw} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-w-A"}
  pf{vw LSL nl} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-l-A"}
  pf{vw LSL nq} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-q-A"}
  pf{vw LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-cb-A"}
  pf{vw LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-cw-A"}
  pf{vw LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-cl-A"}
  pf{vw LSL 2.5} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-w-cf-A"}
  pf{vl LSL nb} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-b-A"}
  pf{vl LSL nw} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-w-A"}
  pf{vl LSL nl} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-l-A"}
  pf{vl LSL nq} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-q-A"}
  pf{vl LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-cb-A"}
  pf{vl LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-cw-A"}
  pf{vl LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-cl-A"}
  pf{vl LSL 2.5} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-l-cf-A"}
  pf{vq LSL nb} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-b-A"}
  pf{vq LSL nw} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-w-A"}
  pf{vq LSL nl} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-l-A"}
  pf{vq LSL nq} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-q-A"}
  pf{vq LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-cb-A"}
  pf{vq LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-cw-A"}
  pf{vq LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-cl-A"}
  pf{vq LSL 2.5} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-q-cf-A"}
  pf{3 LSL nb} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-b-A"}
  pf{3 LSL nw} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-w-A"}
  pf{3 LSL nl} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-l-A"}
  pf{3 LSL nq} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-q-A"}
  pf{3 LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-cb-A"}
  pf{3 LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-cw-A"}
  pf{3 LSL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-cl-A"}
  pf{3 LSL 2.5} : !CheckEq{Peek.l(&gf),$C0000044,"pf-lsl-cb-cf-A"}
  pf{1000 LSL nb} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-b-A"}
  pf{1000 LSL nw} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-w-A"}
  pf{1000 LSL nl} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-l-A"}
  pf{1000 LSL nq} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-q-A"}
  pf{1000 LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-cb-A"}
  pf{1000 LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-cw-A"}
  pf{1000 LSL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-cl-A"}
  pf{1000 LSL 2.5} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-lsl-cw-cf-A"}
  pf{100000 LSL nb} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-b-A"}
  pf{100000 LSL nw} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-w-A"}
  pf{100000 LSL nl} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-l-A"}
  pf{100000 LSL nq} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-q-A"}
  pf{100000 LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-cb-A"}
  pf{100000 LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-cw-A"}
  pf{100000 LSL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-cl-A"}
  pf{100000 LSL 2.5} : !CheckEq{Peek.l(&gf),$C3500053,"pf-lsl-cl-cf-A"}
  pf{1.5 LSL nb} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-b-A"}
  pf{1.5 LSL nw} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-w-A"}
  pf{1.5 LSL nl} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-l-A"}
  pf{1.5 LSL nq} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-q-A"}
  pf{1.5 LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-cb-A"}
  pf{1.5 LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-cw-A"}
  pf{1.5 LSL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-cl-A"}
  pf{1.5 LSL 2.5} : !CheckEq{Peek.l(&gf),$C0000043,"pf-lsl-cf-cf-A"}
  pf{vb LSR nb} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-b-A"}
  pf{vb LSR nw} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-w-A"}
  pf{vb LSR nl} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-l-A"}
  pf{vb LSR nq} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-q-A"}
  pf{vb LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-cb-A"}
  pf{vb LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-cw-A"}
  pf{vb LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-cl-A"}
  pf{vb LSR 2.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-b-cf-A"}
  pf{vw LSR nb} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-b-A"}
  pf{vw LSR nw} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-w-A"}
  pf{vw LSR nl} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-l-A"}
  pf{vw LSR nq} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-q-A"}
  pf{vw LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-cb-A"}
  pf{vw LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-cw-A"}
  pf{vw LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-cl-A"}
  pf{vw LSR 2.5} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-w-cf-A"}
  pf{vl LSR nb} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-b-A"}
  pf{vl LSR nw} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-w-A"}
  pf{vl LSR nl} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-l-A"}
  pf{vl LSR nq} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-q-A"}
  pf{vl LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-cb-A"}
  pf{vl LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-cw-A"}
  pf{vl LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-cl-A"}
  pf{vl LSR 2.5} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-l-cf-A"}
  pf{vq LSR nb} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-b-A"}
  pf{vq LSR nw} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-w-A"}
  pf{vq LSR nl} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-l-A"}
  pf{vq LSR nq} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-q-A"}
  pf{vq LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-cb-A"}
  pf{vq LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-cw-A"}
  pf{vq LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-cl-A"}
  pf{vq LSR 2.5} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-q-cf-A"}
  pf{3 LSR nb} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-b-A"}
  pf{3 LSR nw} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-w-A"}
  pf{3 LSR nl} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-l-A"}
  pf{3 LSR nq} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-q-A"}
  pf{3 LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-cb-A"}
  pf{3 LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-cw-A"}
  pf{3 LSR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-cl-A"}
  pf{3 LSR 2.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-lsr-cb-cf-A"}
  pf{1000 LSR nb} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-b-A"}
  pf{1000 LSR nw} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-w-A"}
  pf{1000 LSR nl} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-l-A"}
  pf{1000 LSR nq} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-q-A"}
  pf{1000 LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-cb-A"}
  pf{1000 LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-cw-A"}
  pf{1000 LSR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-cl-A"}
  pf{1000 LSR 2.5} : !CheckEq{Peek.l(&gf),$FA000048,"pf-lsr-cw-cf-A"}
  pf{100000 LSR nb} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-b-A"}
  pf{100000 LSR nw} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-w-A"}
  pf{100000 LSR nl} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-l-A"}
  pf{100000 LSR nq} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-q-A"}
  pf{100000 LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-cb-A"}
  pf{100000 LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-cw-A"}
  pf{100000 LSR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-cl-A"}
  pf{100000 LSR 2.5} : !CheckEq{Peek.l(&gf),$C350004F,"pf-lsr-cl-cf-A"}
  pf{1.5 LSR nb} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-b-A"}
  pf{1.5 LSR nw} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-w-A"}
  pf{1.5 LSR nl} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-l-A"}
  pf{1.5 LSR nq} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-q-A"}
  pf{1.5 LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-cb-A"}
  pf{1.5 LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-cw-A"}
  pf{1.5 LSR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-cl-A"}
  pf{1.5 LSR 2.5} : !CheckEq{Peek.l(&gf),$C000003F,"pf-lsr-cf-cf-A"}
  pf{vb ASL nb} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-b-A"}
  pf{vb ASL nw} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-w-A"}
  pf{vb ASL nl} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-l-A"}
  pf{vb ASL nq} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-q-A"}
  pf{vb ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-cb-A"}
  pf{vb ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-cw-A"}
  pf{vb ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-cl-A"}
  pf{vb ASL 2.5} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-b-cf-A"}
  pf{vw ASL nb} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-b-A"}
  pf{vw ASL nw} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-w-A"}
  pf{vw ASL nl} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-l-A"}
  pf{vw ASL nq} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-q-A"}
  pf{vw ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-cb-A"}
  pf{vw ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-cw-A"}
  pf{vw ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-cl-A"}
  pf{vw ASL 2.5} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-w-cf-A"}
  pf{vl ASL nb} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-b-A"}
  pf{vl ASL nw} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-w-A"}
  pf{vl ASL nl} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-l-A"}
  pf{vl ASL nq} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-q-A"}
  pf{vl ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-cb-A"}
  pf{vl ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-cw-A"}
  pf{vl ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-cl-A"}
  pf{vl ASL 2.5} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-l-cf-A"}
  pf{vq ASL nb} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-b-A"}
  pf{vq ASL nw} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-w-A"}
  pf{vq ASL nl} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-l-A"}
  pf{vq ASL nq} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-q-A"}
  pf{vq ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-cb-A"}
  pf{vq ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-cw-A"}
  pf{vq ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-cl-A"}
  pf{vq ASL 2.5} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-q-cf-A"}
  pf{3 ASL nb} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-b-A"}
  pf{3 ASL nw} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-w-A"}
  pf{3 ASL nl} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-l-A"}
  pf{3 ASL nq} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-q-A"}
  pf{3 ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-cb-A"}
  pf{3 ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-cw-A"}
  pf{3 ASL 2} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-cl-A"}
  pf{3 ASL 2.5} : !CheckEq{Peek.l(&gf),$C0000044,"pf-asl-cb-cf-A"}
  pf{1000 ASL nb} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-b-A"}
  pf{1000 ASL nw} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-w-A"}
  pf{1000 ASL nl} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-l-A"}
  pf{1000 ASL nq} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-q-A"}
  pf{1000 ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-cb-A"}
  pf{1000 ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-cw-A"}
  pf{1000 ASL 2} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-cl-A"}
  pf{1000 ASL 2.5} : !CheckEq{Peek.l(&gf),$FA00004C,"pf-asl-cw-cf-A"}
  pf{100000 ASL nb} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-b-A"}
  pf{100000 ASL nw} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-w-A"}
  pf{100000 ASL nl} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-l-A"}
  pf{100000 ASL nq} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-q-A"}
  pf{100000 ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-cb-A"}
  pf{100000 ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-cw-A"}
  pf{100000 ASL 2} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-cl-A"}
  pf{100000 ASL 2.5} : !CheckEq{Peek.l(&gf),$C3500053,"pf-asl-cl-cf-A"}
  pf{1.5 ASL nb} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-b-A"}
  pf{1.5 ASL nw} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-w-A"}
  pf{1.5 ASL nl} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-l-A"}
  pf{1.5 ASL nq} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-q-A"}
  pf{1.5 ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-cb-A"}
  pf{1.5 ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-cw-A"}
  pf{1.5 ASL 2} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-cl-A"}
  pf{1.5 ASL 2.5} : !CheckEq{Peek.l(&gf),$C0000043,"pf-asl-cf-cf-A"}
  pf{vb ASR nb} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-b-A"}
  pf{vb ASR nw} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-w-A"}
  pf{vb ASR nl} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-l-A"}
  pf{vb ASR nq} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-q-A"}
  pf{vb ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-cb-A"}
  pf{vb ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-cw-A"}
  pf{vb ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-cl-A"}
  pf{vb ASR 2.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-b-cf-A"}
  pf{vw ASR nb} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-b-A"}
  pf{vw ASR nw} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-w-A"}
  pf{vw ASR nl} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-l-A"}
  pf{vw ASR nq} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-q-A"}
  pf{vw ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-cb-A"}
  pf{vw ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-cw-A"}
  pf{vw ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-cl-A"}
  pf{vw ASR 2.5} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-w-cf-A"}
  pf{vl ASR nb} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-b-A"}
  pf{vl ASR nw} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-w-A"}
  pf{vl ASR nl} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-l-A"}
  pf{vl ASR nq} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-q-A"}
  pf{vl ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-cb-A"}
  pf{vl ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-cw-A"}
  pf{vl ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-cl-A"}
  pf{vl ASR 2.5} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-l-cf-A"}
  pf{vq ASR nb} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-b-A"}
  pf{vq ASR nw} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-w-A"}
  pf{vq ASR nl} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-l-A"}
  pf{vq ASR nq} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-q-A"}
  pf{vq ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-cb-A"}
  pf{vq ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-cw-A"}
  pf{vq ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-cl-A"}
  pf{vq ASR 2.5} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-q-cf-A"}
  pf{3 ASR nb} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-b-A"}
  pf{3 ASR nw} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-w-A"}
  pf{3 ASR nl} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-l-A"}
  pf{3 ASR nq} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-q-A"}
  pf{3 ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-cb-A"}
  pf{3 ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-cw-A"}
  pf{3 ASR 2} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-cl-A"}
  pf{3 ASR 2.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-asr-cb-cf-A"}
  pf{1000 ASR nb} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-b-A"}
  pf{1000 ASR nw} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-w-A"}
  pf{1000 ASR nl} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-l-A"}
  pf{1000 ASR nq} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-q-A"}
  pf{1000 ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-cb-A"}
  pf{1000 ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-cw-A"}
  pf{1000 ASR 2} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-cl-A"}
  pf{1000 ASR 2.5} : !CheckEq{Peek.l(&gf),$FA000048,"pf-asr-cw-cf-A"}
  pf{100000 ASR nb} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-b-A"}
  pf{100000 ASR nw} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-w-A"}
  pf{100000 ASR nl} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-l-A"}
  pf{100000 ASR nq} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-q-A"}
  pf{100000 ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-cb-A"}
  pf{100000 ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-cw-A"}
  pf{100000 ASR 2} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-cl-A"}
  pf{100000 ASR 2.5} : !CheckEq{Peek.l(&gf),$C350004F,"pf-asr-cl-cf-A"}
  pf{1.5 ASR nb} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-b-A"}
  pf{1.5 ASR nw} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-w-A"}
  pf{1.5 ASR nl} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-l-A"}
  pf{1.5 ASR nq} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-q-A"}
  pf{1.5 ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-cb-A"}
  pf{1.5 ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-cw-A"}
  pf{1.5 ASR 2} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-cl-A"}
  pf{1.5 ASR 2.5} : !CheckEq{Peek.l(&gf),$C000003F,"pf-asr-cf-cf-A"}
!EndTestCase
