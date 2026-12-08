; compiler-expr-1235-pf-b-now-01 (#1235) - expression matrix: named
; cells, context pf, value set B, 456 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the source compiles and each cell has the value of the rework's rules
; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the original refuses a cell of
; it (Illegal Operator for Type), so nothing runs: the declared deviations.
; cells: pf-not-b-B pf-not-w-B pf-not-l-B pf-not-q-B pf-not-cb-B
; cells: pf-not-cw-B pf-not-cl-B pf-not-cf-B pf-and-b-b-B pf-and-b-w-B
; cells: pf-and-b-l-B pf-and-b-q-B pf-and-b-cb-B pf-and-b-cw-B
; cells: pf-and-b-cl-B pf-and-b-cf-B pf-and-w-b-B pf-and-w-w-B
; cells: pf-and-w-l-B pf-and-w-q-B pf-and-w-cb-B pf-and-w-cw-B
; cells: pf-and-w-cl-B pf-and-w-cf-B pf-and-l-b-B pf-and-l-w-B
; cells: pf-and-l-l-B pf-and-l-q-B pf-and-l-cb-B pf-and-l-cw-B
; cells: pf-and-l-cl-B pf-and-l-cf-B pf-and-q-b-B pf-and-q-w-B
; cells: pf-and-q-l-B pf-and-q-q-B pf-and-q-cb-B pf-and-q-cw-B
; cells: pf-and-q-cl-B pf-and-q-cf-B pf-and-cb-b-B pf-and-cb-w-B
; cells: pf-and-cb-l-B pf-and-cb-q-B pf-and-cb-cb-B pf-and-cb-cw-B
; cells: pf-and-cb-cl-B pf-and-cb-cf-B pf-and-cw-b-B pf-and-cw-w-B
; cells: pf-and-cw-l-B pf-and-cw-q-B pf-and-cw-cb-B pf-and-cw-cw-B
; cells: pf-and-cw-cl-B pf-and-cw-cf-B pf-and-cl-b-B pf-and-cl-w-B
; cells: pf-and-cl-l-B pf-and-cl-q-B pf-and-cl-cb-B pf-and-cl-cw-B
; cells: pf-and-cl-cl-B pf-and-cl-cf-B pf-and-cf-b-B pf-and-cf-w-B
; cells: pf-and-cf-l-B pf-and-cf-q-B pf-and-cf-cb-B pf-and-cf-cw-B
; cells: pf-and-cf-cl-B pf-and-cf-cf-B pf-or-b-b-B pf-or-b-w-B
; cells: pf-or-b-l-B pf-or-b-q-B pf-or-b-cb-B pf-or-b-cw-B pf-or-b-cl-B
; cells: pf-or-b-cf-B pf-or-w-b-B pf-or-w-w-B pf-or-w-l-B pf-or-w-q-B
; cells: pf-or-w-cb-B pf-or-w-cw-B pf-or-w-cl-B pf-or-w-cf-B pf-or-l-b-B
; cells: pf-or-l-w-B pf-or-l-l-B pf-or-l-q-B pf-or-l-cb-B pf-or-l-cw-B
; cells: pf-or-l-cl-B pf-or-l-cf-B pf-or-q-b-B pf-or-q-w-B pf-or-q-l-B
; cells: pf-or-q-q-B pf-or-q-cb-B pf-or-q-cw-B pf-or-q-cl-B pf-or-q-cf-B
; cells: pf-or-cb-b-B pf-or-cb-w-B pf-or-cb-l-B pf-or-cb-q-B
; cells: pf-or-cb-cb-B pf-or-cb-cw-B pf-or-cb-cl-B pf-or-cb-cf-B
; cells: pf-or-cw-b-B pf-or-cw-w-B pf-or-cw-l-B pf-or-cw-q-B
; cells: pf-or-cw-cb-B pf-or-cw-cw-B pf-or-cw-cl-B pf-or-cw-cf-B
; cells: pf-or-cl-b-B pf-or-cl-w-B pf-or-cl-l-B pf-or-cl-q-B
; cells: pf-or-cl-cb-B pf-or-cl-cw-B pf-or-cl-cl-B pf-or-cl-cf-B
; cells: pf-or-cf-b-B pf-or-cf-w-B pf-or-cf-l-B pf-or-cf-q-B
; cells: pf-or-cf-cb-B pf-or-cf-cw-B pf-or-cf-cl-B pf-or-cf-cf-B
; cells: pf-eor-b-b-B pf-eor-b-w-B pf-eor-b-l-B pf-eor-b-q-B
; cells: pf-eor-b-cb-B pf-eor-b-cw-B pf-eor-b-cl-B pf-eor-b-cf-B
; cells: pf-eor-w-b-B pf-eor-w-w-B pf-eor-w-l-B pf-eor-w-q-B
; cells: pf-eor-w-cb-B pf-eor-w-cw-B pf-eor-w-cl-B pf-eor-w-cf-B
; cells: pf-eor-l-b-B pf-eor-l-w-B pf-eor-l-l-B pf-eor-l-q-B
; cells: pf-eor-l-cb-B pf-eor-l-cw-B pf-eor-l-cl-B pf-eor-l-cf-B
; cells: pf-eor-q-b-B pf-eor-q-w-B pf-eor-q-l-B pf-eor-q-q-B
; cells: pf-eor-q-cb-B pf-eor-q-cw-B pf-eor-q-cl-B pf-eor-q-cf-B
; cells: pf-eor-cb-b-B pf-eor-cb-w-B pf-eor-cb-l-B pf-eor-cb-q-B
; cells: pf-eor-cb-cb-B pf-eor-cb-cw-B pf-eor-cb-cl-B pf-eor-cb-cf-B
; cells: pf-eor-cw-b-B pf-eor-cw-w-B pf-eor-cw-l-B pf-eor-cw-q-B
; cells: pf-eor-cw-cb-B pf-eor-cw-cw-B pf-eor-cw-cl-B pf-eor-cw-cf-B
; cells: pf-eor-cl-b-B pf-eor-cl-w-B pf-eor-cl-l-B pf-eor-cl-q-B
; cells: pf-eor-cl-cb-B pf-eor-cl-cw-B pf-eor-cl-cl-B pf-eor-cl-cf-B
; cells: pf-eor-cf-b-B pf-eor-cf-w-B pf-eor-cf-l-B pf-eor-cf-q-B
; cells: pf-eor-cf-cb-B pf-eor-cf-cw-B pf-eor-cf-cl-B pf-eor-cf-cf-B
; cells: pf-lsl-b-b-B pf-lsl-b-w-B pf-lsl-b-l-B pf-lsl-b-q-B
; cells: pf-lsl-b-cb-B pf-lsl-b-cw-B pf-lsl-b-cl-B pf-lsl-b-cf-B
; cells: pf-lsl-w-b-B pf-lsl-w-w-B pf-lsl-w-l-B pf-lsl-w-q-B
; cells: pf-lsl-w-cb-B pf-lsl-w-cw-B pf-lsl-w-cl-B pf-lsl-w-cf-B
; cells: pf-lsl-l-b-B pf-lsl-l-w-B pf-lsl-l-l-B pf-lsl-l-q-B
; cells: pf-lsl-l-cb-B pf-lsl-l-cw-B pf-lsl-l-cl-B pf-lsl-l-cf-B
; cells: pf-lsl-q-b-B pf-lsl-q-w-B pf-lsl-q-l-B pf-lsl-q-q-B
; cells: pf-lsl-q-cb-B pf-lsl-q-cw-B pf-lsl-q-cl-B pf-lsl-q-cf-B
; cells: pf-lsl-cb-b-B pf-lsl-cb-w-B pf-lsl-cb-l-B pf-lsl-cb-q-B
; cells: pf-lsl-cb-cb-B pf-lsl-cb-cw-B pf-lsl-cb-cl-B pf-lsl-cb-cf-B
; cells: pf-lsl-cw-b-B pf-lsl-cw-w-B pf-lsl-cw-l-B pf-lsl-cw-q-B
; cells: pf-lsl-cw-cb-B pf-lsl-cw-cw-B pf-lsl-cw-cl-B pf-lsl-cw-cf-B
; cells: pf-lsl-cl-b-B pf-lsl-cl-w-B pf-lsl-cl-l-B pf-lsl-cl-q-B
; cells: pf-lsl-cl-cb-B pf-lsl-cl-cw-B pf-lsl-cl-cl-B pf-lsl-cl-cf-B
; cells: pf-lsl-cf-b-B pf-lsl-cf-w-B pf-lsl-cf-l-B pf-lsl-cf-q-B
; cells: pf-lsl-cf-cb-B pf-lsl-cf-cw-B pf-lsl-cf-cl-B pf-lsl-cf-cf-B
; cells: pf-lsr-b-b-B pf-lsr-b-w-B pf-lsr-b-l-B pf-lsr-b-q-B
; cells: pf-lsr-b-cb-B pf-lsr-b-cw-B pf-lsr-b-cl-B pf-lsr-b-cf-B
; cells: pf-lsr-w-b-B pf-lsr-w-w-B pf-lsr-w-l-B pf-lsr-w-q-B
; cells: pf-lsr-w-cb-B pf-lsr-w-cw-B pf-lsr-w-cl-B pf-lsr-w-cf-B
; cells: pf-lsr-l-b-B pf-lsr-l-w-B pf-lsr-l-l-B pf-lsr-l-q-B
; cells: pf-lsr-l-cb-B pf-lsr-l-cw-B pf-lsr-l-cl-B pf-lsr-l-cf-B
; cells: pf-lsr-q-b-B pf-lsr-q-w-B pf-lsr-q-l-B pf-lsr-q-q-B
; cells: pf-lsr-q-cb-B pf-lsr-q-cw-B pf-lsr-q-cl-B pf-lsr-q-cf-B
; cells: pf-lsr-cb-b-B pf-lsr-cb-w-B pf-lsr-cb-l-B pf-lsr-cb-q-B
; cells: pf-lsr-cb-cb-B pf-lsr-cb-cw-B pf-lsr-cb-cl-B pf-lsr-cb-cf-B
; cells: pf-lsr-cw-b-B pf-lsr-cw-w-B pf-lsr-cw-l-B pf-lsr-cw-q-B
; cells: pf-lsr-cw-cb-B pf-lsr-cw-cw-B pf-lsr-cw-cl-B pf-lsr-cw-cf-B
; cells: pf-lsr-cl-b-B pf-lsr-cl-w-B pf-lsr-cl-l-B pf-lsr-cl-q-B
; cells: pf-lsr-cl-cb-B pf-lsr-cl-cw-B pf-lsr-cl-cl-B pf-lsr-cl-cf-B
; cells: pf-lsr-cf-b-B pf-lsr-cf-w-B pf-lsr-cf-l-B pf-lsr-cf-q-B
; cells: pf-lsr-cf-cb-B pf-lsr-cf-cw-B pf-lsr-cf-cl-B pf-lsr-cf-cf-B
; cells: pf-asl-b-b-B pf-asl-b-w-B pf-asl-b-l-B pf-asl-b-q-B
; cells: pf-asl-b-cb-B pf-asl-b-cw-B pf-asl-b-cl-B pf-asl-b-cf-B
; cells: pf-asl-w-b-B pf-asl-w-w-B pf-asl-w-l-B pf-asl-w-q-B
; cells: pf-asl-w-cb-B pf-asl-w-cw-B pf-asl-w-cl-B pf-asl-w-cf-B
; cells: pf-asl-l-b-B pf-asl-l-w-B pf-asl-l-l-B pf-asl-l-q-B
; cells: pf-asl-l-cb-B pf-asl-l-cw-B pf-asl-l-cl-B pf-asl-l-cf-B
; cells: pf-asl-q-b-B pf-asl-q-w-B pf-asl-q-l-B pf-asl-q-q-B
; cells: pf-asl-q-cb-B pf-asl-q-cw-B pf-asl-q-cl-B pf-asl-q-cf-B
; cells: pf-asl-cb-b-B pf-asl-cb-w-B pf-asl-cb-l-B pf-asl-cb-q-B
; cells: pf-asl-cb-cb-B pf-asl-cb-cw-B pf-asl-cb-cl-B pf-asl-cb-cf-B
; cells: pf-asl-cw-b-B pf-asl-cw-w-B pf-asl-cw-l-B pf-asl-cw-q-B
; cells: pf-asl-cw-cb-B pf-asl-cw-cw-B pf-asl-cw-cl-B pf-asl-cw-cf-B
; cells: pf-asl-cl-b-B pf-asl-cl-w-B pf-asl-cl-l-B pf-asl-cl-q-B
; cells: pf-asl-cl-cb-B pf-asl-cl-cw-B pf-asl-cl-cl-B pf-asl-cl-cf-B
; cells: pf-asl-cf-b-B pf-asl-cf-w-B pf-asl-cf-l-B pf-asl-cf-q-B
; cells: pf-asl-cf-cb-B pf-asl-cf-cw-B pf-asl-cf-cl-B pf-asl-cf-cf-B
; cells: pf-asr-b-b-B pf-asr-b-w-B pf-asr-b-l-B pf-asr-b-q-B
; cells: pf-asr-b-cb-B pf-asr-b-cw-B pf-asr-b-cl-B pf-asr-b-cf-B
; cells: pf-asr-w-b-B pf-asr-w-w-B pf-asr-w-l-B pf-asr-w-q-B
; cells: pf-asr-w-cb-B pf-asr-w-cw-B pf-asr-w-cl-B pf-asr-w-cf-B
; cells: pf-asr-l-b-B pf-asr-l-w-B pf-asr-l-l-B pf-asr-l-q-B
; cells: pf-asr-l-cb-B pf-asr-l-cw-B pf-asr-l-cl-B pf-asr-l-cf-B
; cells: pf-asr-q-b-B pf-asr-q-w-B pf-asr-q-l-B pf-asr-q-q-B
; cells: pf-asr-q-cb-B pf-asr-q-cw-B pf-asr-q-cl-B pf-asr-q-cf-B
; cells: pf-asr-cb-b-B pf-asr-cb-w-B pf-asr-cb-l-B pf-asr-cb-q-B
; cells: pf-asr-cb-cb-B pf-asr-cb-cw-B pf-asr-cb-cl-B pf-asr-cb-cf-B
; cells: pf-asr-cw-b-B pf-asr-cw-w-B pf-asr-cw-l-B pf-asr-cw-q-B
; cells: pf-asr-cw-cb-B pf-asr-cw-cw-B pf-asr-cw-cl-B pf-asr-cw-cf-B
; cells: pf-asr-cl-b-B pf-asr-cl-w-B pf-asr-cl-l-B pf-asr-cl-q-B
; cells: pf-asr-cl-cb-B pf-asr-cl-cw-B pf-asr-cl-cl-B pf-asr-cl-cf-B
; cells: pf-asr-cf-b-B pf-asr-cf-w-B pf-asr-cf-l-B pf-asr-cf-q-B
; cells: pf-asr-cf-cb-B pf-asr-cf-cw-B pf-asr-cf-cl-B pf-asr-cf-cf-B
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
DEFTYPE .f gf
Statement pf{x.f}
  SHARED gf
  gf=x
End Statement
!TestCase{cells}
  vb.b=-3 : vw.w=-1000 : vl.l=-100000 : vq.q=-1.5
  nb.b=3 : nw.w=3 : nl.l=3 : nq.q=3
  pf{NOT vb} : !CheckEq{Peek.l(&gf),$80000042,"pf-not-b-B"}
  pf{NOT vw} : !CheckEq{Peek.l(&gf),$F9C0004A,"pf-not-w-B"}
  pf{NOT vl} : !CheckEq{Peek.l(&gf),$C34F8051,"pf-not-l-B"}
  pf{NOT vq} : !CheckEq{Peek.l(&gf),$80000041,"pf-not-q-B"}
  pf{NOT -3} : !CheckEq{Peek.l(&gf),$80000042,"pf-not-cb-B"}
  pf{NOT -1000} : !CheckEq{Peek.l(&gf),$F9C0004A,"pf-not-cw-B"}
  pf{NOT -100000} : !CheckEq{Peek.l(&gf),$C34F8051,"pf-not-cl-B"}
  pf{NOT -1.5} : !CheckEq{Peek.l(&gf),$80000041,"pf-not-cf-B"}
  pf{vb AND vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-and-b-b-B"}
  pf{vb AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-b-w-B"}
  pf{vb AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-b-l-B"}
  pf{vb AND vq} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-b-q-B"}
  pf{vb AND -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-and-b-cb-B"}
  pf{vb AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-b-cw-B"}
  pf{vb AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-b-cl-B"}
  pf{vb AND -1.5} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-b-cf-B"}
  pf{vw AND vb} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-b-B"}
  pf{vw AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-w-B"}
  pf{vw AND vl} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-w-l-B"}
  pf{vw AND vq} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-q-B"}
  pf{vw AND -3} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-cb-B"}
  pf{vw AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-cw-B"}
  pf{vw AND -100000} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-w-cl-B"}
  pf{vw AND -1.5} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-w-cf-B"}
  pf{vl AND vb} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-b-B"}
  pf{vl AND vw} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-l-w-B"}
  pf{vl AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-l-B"}
  pf{vl AND vq} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-q-B"}
  pf{vl AND -3} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-cb-B"}
  pf{vl AND -1000} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-l-cw-B"}
  pf{vl AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-cl-B"}
  pf{vl AND -1.5} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-l-cf-B"}
  pf{vq AND vb} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-q-b-B"}
  pf{vq AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-q-w-B"}
  pf{vq AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-q-l-B"}
  pf{vq AND vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-and-q-q-B"}
  pf{vq AND -3} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-q-cb-B"}
  pf{vq AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-q-cw-B"}
  pf{vq AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-q-cl-B"}
  pf{vq AND -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-and-q-cf-B"}
  pf{-3 AND vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-and-cb-b-B"}
  pf{-3 AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cb-w-B"}
  pf{-3 AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cb-l-B"}
  pf{-3 AND vq} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-cb-q-B"}
  pf{-3 AND -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-and-cb-cb-B"}
  pf{-3 AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cb-cw-B"}
  pf{-3 AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cb-cl-B"}
  pf{-3 AND -1.5} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-cb-cf-B"}
  pf{-1000 AND vb} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-b-B"}
  pf{-1000 AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-w-B"}
  pf{-1000 AND vl} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-cw-l-B"}
  pf{-1000 AND vq} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-q-B"}
  pf{-1000 AND -3} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-cb-B"}
  pf{-1000 AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-cw-B"}
  pf{-1000 AND -100000} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-cw-cl-B"}
  pf{-1000 AND -1.5} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cw-cf-B"}
  pf{-100000 AND vb} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-b-B"}
  pf{-100000 AND vw} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-cl-w-B"}
  pf{-100000 AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-l-B"}
  pf{-100000 AND vq} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-q-B"}
  pf{-100000 AND -3} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-cb-B"}
  pf{-100000 AND -1000} : !CheckEq{Peek.l(&gf),$C40000D1,"pf-and-cl-cw-B"}
  pf{-100000 AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-cl-B"}
  pf{-100000 AND -1.5} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cl-cf-B"}
  pf{-1.5 AND vb} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-cf-b-B"}
  pf{-1.5 AND vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cf-w-B"}
  pf{-1.5 AND vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cf-l-B"}
  pf{-1.5 AND vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-and-cf-q-B"}
  pf{-1.5 AND -3} : !CheckEq{Peek.l(&gf),$800000C3,"pf-and-cf-cb-B"}
  pf{-1.5 AND -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-and-cf-cw-B"}
  pf{-1.5 AND -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-and-cf-cl-B"}
  pf{-1.5 AND -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-and-cf-cf-B"}
  pf{vb OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-b-B"}
  pf{vb OR vw} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-w-B"}
  pf{vb OR vl} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-l-B"}
  pf{vb OR vq} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-b-q-B"}
  pf{vb OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-cb-B"}
  pf{vb OR -1000} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-cw-B"}
  pf{vb OR -100000} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-b-cl-B"}
  pf{vb OR -1.5} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-b-cf-B"}
  pf{vw OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-w-b-B"}
  pf{vw OR vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-or-w-w-B"}
  pf{vw OR vl} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-w-l-B"}
  pf{vw OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-w-q-B"}
  pf{vw OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-w-cb-B"}
  pf{vw OR -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-or-w-cw-B"}
  pf{vw OR -100000} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-w-cl-B"}
  pf{vw OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-w-cf-B"}
  pf{vl OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-l-b-B"}
  pf{vl OR vw} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-l-w-B"}
  pf{vl OR vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-or-l-l-B"}
  pf{vl OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-l-q-B"}
  pf{vl OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-l-cb-B"}
  pf{vl OR -1000} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-l-cw-B"}
  pf{vl OR -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-or-l-cl-B"}
  pf{vl OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-l-cf-B"}
  pf{vq OR vb} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-q-b-B"}
  pf{vq OR vw} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-w-B"}
  pf{vq OR vl} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-l-B"}
  pf{vq OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-q-B"}
  pf{vq OR -3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-q-cb-B"}
  pf{vq OR -1000} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-cw-B"}
  pf{vq OR -100000} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-cl-B"}
  pf{vq OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-q-cf-B"}
  pf{-3 OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-b-B"}
  pf{-3 OR vw} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-w-B"}
  pf{-3 OR vl} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-l-B"}
  pf{-3 OR vq} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-cb-q-B"}
  pf{-3 OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-cb-B"}
  pf{-3 OR -1000} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-cw-B"}
  pf{-3 OR -100000} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cb-cl-B"}
  pf{-3 OR -1.5} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-cb-cf-B"}
  pf{-1000 OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cw-b-B"}
  pf{-1000 OR vw} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-or-cw-w-B"}
  pf{-1000 OR vl} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-cw-l-B"}
  pf{-1000 OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cw-q-B"}
  pf{-1000 OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cw-cb-B"}
  pf{-1000 OR -1000} : !CheckEq{Peek.l(&gf),$FA0000CA,"pf-or-cw-cw-B"}
  pf{-1000 OR -100000} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-cw-cl-B"}
  pf{-1000 OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cw-cf-B"}
  pf{-100000 OR vb} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cl-b-B"}
  pf{-100000 OR vw} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-cl-w-B"}
  pf{-100000 OR vl} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-or-cl-l-B"}
  pf{-100000 OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cl-q-B"}
  pf{-100000 OR -3} : !CheckEq{Peek.l(&gf),$C00000C2,"pf-or-cl-cb-B"}
  pf{-100000 OR -1000} : !CheckEq{Peek.l(&gf),$A20000CA,"pf-or-cl-cw-B"}
  pf{-100000 OR -100000} : !CheckEq{Peek.l(&gf),$C35000D1,"pf-or-cl-cl-B"}
  pf{-100000 OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cl-cf-B"}
  pf{-1.5 OR vb} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-cf-b-B"}
  pf{-1.5 OR vw} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-w-B"}
  pf{-1.5 OR vl} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-l-B"}
  pf{-1.5 OR vq} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-q-B"}
  pf{-1.5 OR -3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-or-cf-cb-B"}
  pf{-1.5 OR -1000} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-cw-B"}
  pf{-1.5 OR -100000} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-cl-B"}
  pf{-1.5 OR -1.5} : !CheckEq{Peek.l(&gf),$800000C2,"pf-or-cf-cf-B"}
  pf{vb EOR vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-b-b-B"}
  pf{vb EOR vw} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-b-w-B"}
  pf{vb EOR vl} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-b-l-B"}
  pf{vb EOR vq} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-b-q-B"}
  pf{vb EOR -3} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-b-cb-B"}
  pf{vb EOR -1000} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-b-cw-B"}
  pf{vb EOR -100000} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-b-cl-B"}
  pf{vb EOR -1.5} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-b-cf-B"}
  pf{vw EOR vb} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-w-b-B"}
  pf{vw EOR vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-w-w-B"}
  pf{vw EOR vl} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-w-l-B"}
  pf{vw EOR vq} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-w-q-B"}
  pf{vw EOR -3} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-w-cb-B"}
  pf{vw EOR -1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-w-cw-B"}
  pf{vw EOR -100000} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-w-cl-B"}
  pf{vw EOR -1.5} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-w-cf-B"}
  pf{vl EOR vb} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-l-b-B"}
  pf{vl EOR vw} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-l-w-B"}
  pf{vl EOR vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-l-l-B"}
  pf{vl EOR vq} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-l-q-B"}
  pf{vl EOR -3} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-l-cb-B"}
  pf{vl EOR -1000} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-l-cw-B"}
  pf{vl EOR -100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-l-cl-B"}
  pf{vl EOR -1.5} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-l-cf-B"}
  pf{vq EOR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-q-b-B"}
  pf{vq EOR vw} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-q-w-B"}
  pf{vq EOR vl} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-q-l-B"}
  pf{vq EOR vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-q-q-B"}
  pf{vq EOR -3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-q-cb-B"}
  pf{vq EOR -1000} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-q-cw-B"}
  pf{vq EOR -100000} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-q-cl-B"}
  pf{vq EOR -1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-q-cf-B"}
  pf{-3 EOR vb} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cb-b-B"}
  pf{-3 EOR vw} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-cb-w-B"}
  pf{-3 EOR vl} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-cb-l-B"}
  pf{-3 EOR vq} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-cb-q-B"}
  pf{-3 EOR -3} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cb-cb-B"}
  pf{-3 EOR -1000} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-cb-cw-B"}
  pf{-3 EOR -100000} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-cb-cl-B"}
  pf{-3 EOR -1.5} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-cb-cf-B"}
  pf{-1000 EOR vb} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-cw-b-B"}
  pf{-1000 EOR vw} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cw-w-B"}
  pf{-1000 EOR vl} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-cw-l-B"}
  pf{-1000 EOR vq} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-cw-q-B"}
  pf{-1000 EOR -3} : !CheckEq{Peek.l(&gf),$F940004A,"pf-eor-cw-cb-B"}
  pf{-1000 EOR -1000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cw-cw-B"}
  pf{-1000 EOR -100000} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-cw-cl-B"}
  pf{-1000 EOR -1.5} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-cw-cf-B"}
  pf{-100000 EOR vb} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-cl-b-B"}
  pf{-100000 EOR vw} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-cl-w-B"}
  pf{-100000 EOR vl} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cl-l-B"}
  pf{-100000 EOR vq} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-cl-q-B"}
  pf{-100000 EOR -3} : !CheckEq{Peek.l(&gf),$C34E8051,"pf-eor-cl-cb-B"}
  pf{-100000 EOR -1000} : !CheckEq{Peek.l(&gf),$C2BC0051,"pf-eor-cl-cw-B"}
  pf{-100000 EOR -100000} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cl-cl-B"}
  pf{-100000 EOR -1.5} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-cl-cf-B"}
  pf{-1.5 EOR vb} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-cf-b-B"}
  pf{-1.5 EOR vw} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-cf-w-B"}
  pf{-1.5 EOR vl} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-cf-l-B"}
  pf{-1.5 EOR vq} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cf-q-B"}
  pf{-1.5 EOR -3} : !CheckEq{Peek.l(&gf),$C0000042,"pf-eor-cf-cb-B"}
  pf{-1.5 EOR -1000} : !CheckEq{Peek.l(&gf),$F980004A,"pf-eor-cf-cw-B"}
  pf{-1.5 EOR -100000} : !CheckEq{Peek.l(&gf),$C34F0051,"pf-eor-cf-cl-B"}
  pf{-1.5 EOR -1.5} : !CheckEq{Peek.l(&gf),$00000000,"pf-eor-cf-cf-B"}
  pf{vb LSL nb} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-b-B"}
  pf{vb LSL nw} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-w-B"}
  pf{vb LSL nl} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-l-B"}
  pf{vb LSL nq} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-q-B"}
  pf{vb LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-cb-B"}
  pf{vb LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-cw-B"}
  pf{vb LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-cl-B"}
  pf{vb LSL 3.5} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-b-cf-B"}
  pf{vw LSL nb} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-b-B"}
  pf{vw LSL nw} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-w-B"}
  pf{vw LSL nl} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-l-B"}
  pf{vw LSL nq} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-q-B"}
  pf{vw LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-cb-B"}
  pf{vw LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-cw-B"}
  pf{vw LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-cl-B"}
  pf{vw LSL 3.5} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-w-cf-B"}
  pf{vl LSL nb} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-b-B"}
  pf{vl LSL nw} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-w-B"}
  pf{vl LSL nl} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-l-B"}
  pf{vl LSL nq} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-q-B"}
  pf{vl LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-cb-B"}
  pf{vl LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-cw-B"}
  pf{vl LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-cl-B"}
  pf{vl LSL 3.5} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-l-cf-B"}
  pf{vq LSL nb} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-b-B"}
  pf{vq LSL nw} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-w-B"}
  pf{vq LSL nl} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-l-B"}
  pf{vq LSL nq} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-q-B"}
  pf{vq LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-cb-B"}
  pf{vq LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-cw-B"}
  pf{vq LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-cl-B"}
  pf{vq LSL 3.5} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-q-cf-B"}
  pf{-3 LSL nb} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-b-B"}
  pf{-3 LSL nw} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-w-B"}
  pf{-3 LSL nl} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-l-B"}
  pf{-3 LSL nq} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-q-B"}
  pf{-3 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-cb-B"}
  pf{-3 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-cw-B"}
  pf{-3 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-cl-B"}
  pf{-3 LSL 3.5} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-lsl-cb-cf-B"}
  pf{-1000 LSL nb} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-b-B"}
  pf{-1000 LSL nw} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-w-B"}
  pf{-1000 LSL nl} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-l-B"}
  pf{-1000 LSL nq} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-q-B"}
  pf{-1000 LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-cb-B"}
  pf{-1000 LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-cw-B"}
  pf{-1000 LSL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-cl-B"}
  pf{-1000 LSL 3.5} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-lsl-cw-cf-B"}
  pf{-100000 LSL nb} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-b-B"}
  pf{-100000 LSL nw} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-w-B"}
  pf{-100000 LSL nl} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-l-B"}
  pf{-100000 LSL nq} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-q-B"}
  pf{-100000 LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-cb-B"}
  pf{-100000 LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-cw-B"}
  pf{-100000 LSL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-cl-B"}
  pf{-100000 LSL 3.5} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-lsl-cl-cf-B"}
  pf{-1.5 LSL nb} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-b-B"}
  pf{-1.5 LSL nw} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-w-B"}
  pf{-1.5 LSL nl} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-l-B"}
  pf{-1.5 LSL nq} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-q-B"}
  pf{-1.5 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-cb-B"}
  pf{-1.5 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-cw-B"}
  pf{-1.5 LSL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-cl-B"}
  pf{-1.5 LSL 3.5} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-lsl-cf-cf-B"}
  pf{vb LSR nb} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-b-B"}
  pf{vb LSR nw} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-w-B"}
  pf{vb LSR nl} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-l-B"}
  pf{vb LSR nq} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-q-B"}
  pf{vb LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-cb-B"}
  pf{vb LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-cw-B"}
  pf{vb LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-cl-B"}
  pf{vb LSR 3.5} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-b-cf-B"}
  pf{vw LSR nb} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-b-B"}
  pf{vw LSR nw} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-w-B"}
  pf{vw LSR nl} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-l-B"}
  pf{vw LSR nq} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-q-B"}
  pf{vw LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-cb-B"}
  pf{vw LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-cw-B"}
  pf{vw LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-cl-B"}
  pf{vw LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-w-cf-B"}
  pf{vl LSR nb} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-b-B"}
  pf{vl LSR nw} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-w-B"}
  pf{vl LSR nl} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-l-B"}
  pf{vl LSR nq} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-q-B"}
  pf{vl LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-cb-B"}
  pf{vl LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-cw-B"}
  pf{vl LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-cl-B"}
  pf{vl LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-l-cf-B"}
  pf{vq LSR nb} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-b-B"}
  pf{vq LSR nw} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-w-B"}
  pf{vq LSR nl} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-l-B"}
  pf{vq LSR nq} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-q-B"}
  pf{vq LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-cb-B"}
  pf{vq LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-cw-B"}
  pf{vq LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-cl-B"}
  pf{vq LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-q-cf-B"}
  pf{-3 LSR nb} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-b-B"}
  pf{-3 LSR nw} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-w-B"}
  pf{-3 LSR nl} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-l-B"}
  pf{-3 LSR nq} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-q-B"}
  pf{-3 LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-cb-B"}
  pf{-3 LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-cw-B"}
  pf{-3 LSR 3} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-cl-B"}
  pf{-3 LSR 3.5} : !CheckEq{Peek.l(&gf),$8000005E,"pf-lsr-cb-cf-B"}
  pf{-1000 LSR nb} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-b-B"}
  pf{-1000 LSR nw} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-w-B"}
  pf{-1000 LSR nl} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-l-B"}
  pf{-1000 LSR nq} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-q-B"}
  pf{-1000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-cb-B"}
  pf{-1000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-cw-B"}
  pf{-1000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-cl-B"}
  pf{-1000 LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFFFC5D,"pf-lsr-cw-cf-B"}
  pf{-100000 LSR nb} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-b-B"}
  pf{-100000 LSR nw} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-w-B"}
  pf{-100000 LSR nl} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-l-B"}
  pf{-100000 LSR nq} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-q-B"}
  pf{-100000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-cb-B"}
  pf{-100000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-cw-B"}
  pf{-100000 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-cl-B"}
  pf{-100000 LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFE795D,"pf-lsr-cl-cf-B"}
  pf{-1.5 LSR nb} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-b-B"}
  pf{-1.5 LSR nw} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-w-B"}
  pf{-1.5 LSR nl} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-l-B"}
  pf{-1.5 LSR nq} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-q-B"}
  pf{-1.5 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-cb-B"}
  pf{-1.5 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-cw-B"}
  pf{-1.5 LSR 3} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-cl-B"}
  pf{-1.5 LSR 3.5} : !CheckEq{Peek.l(&gf),$FFFE804D,"pf-lsr-cf-cf-B"}
  pf{vb ASL nb} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-b-B"}
  pf{vb ASL nw} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-w-B"}
  pf{vb ASL nl} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-l-B"}
  pf{vb ASL nq} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-q-B"}
  pf{vb ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-cb-B"}
  pf{vb ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-cw-B"}
  pf{vb ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-cl-B"}
  pf{vb ASL 3.5} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-b-cf-B"}
  pf{vw ASL nb} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-b-B"}
  pf{vw ASL nw} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-w-B"}
  pf{vw ASL nl} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-l-B"}
  pf{vw ASL nq} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-q-B"}
  pf{vw ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-cb-B"}
  pf{vw ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-cw-B"}
  pf{vw ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-cl-B"}
  pf{vw ASL 3.5} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-w-cf-B"}
  pf{vl ASL nb} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-b-B"}
  pf{vl ASL nw} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-w-B"}
  pf{vl ASL nl} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-l-B"}
  pf{vl ASL nq} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-q-B"}
  pf{vl ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-cb-B"}
  pf{vl ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-cw-B"}
  pf{vl ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-cl-B"}
  pf{vl ASL 3.5} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-l-cf-B"}
  pf{vq ASL nb} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-b-B"}
  pf{vq ASL nw} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-w-B"}
  pf{vq ASL nl} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-l-B"}
  pf{vq ASL nq} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-q-B"}
  pf{vq ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-cb-B"}
  pf{vq ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-cw-B"}
  pf{vq ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-cl-B"}
  pf{vq ASL 3.5} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-q-cf-B"}
  pf{-3 ASL nb} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-b-B"}
  pf{-3 ASL nw} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-w-B"}
  pf{-3 ASL nl} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-l-B"}
  pf{-3 ASL nq} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-q-B"}
  pf{-3 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-cb-B"}
  pf{-3 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-cw-B"}
  pf{-3 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-cl-B"}
  pf{-3 ASL 3.5} : !CheckEq{Peek.l(&gf),$C00000C5,"pf-asl-cb-cf-B"}
  pf{-1000 ASL nb} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-b-B"}
  pf{-1000 ASL nw} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-w-B"}
  pf{-1000 ASL nl} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-l-B"}
  pf{-1000 ASL nq} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-q-B"}
  pf{-1000 ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-cb-B"}
  pf{-1000 ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-cw-B"}
  pf{-1000 ASL 3} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-cl-B"}
  pf{-1000 ASL 3.5} : !CheckEq{Peek.l(&gf),$FA0000CD,"pf-asl-cw-cf-B"}
  pf{-100000 ASL nb} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-b-B"}
  pf{-100000 ASL nw} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-w-B"}
  pf{-100000 ASL nl} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-l-B"}
  pf{-100000 ASL nq} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-q-B"}
  pf{-100000 ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-cb-B"}
  pf{-100000 ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-cw-B"}
  pf{-100000 ASL 3} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-cl-B"}
  pf{-100000 ASL 3.5} : !CheckEq{Peek.l(&gf),$C35000D4,"pf-asl-cl-cf-B"}
  pf{-1.5 ASL nb} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-b-B"}
  pf{-1.5 ASL nw} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-w-B"}
  pf{-1.5 ASL nl} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-l-B"}
  pf{-1.5 ASL nq} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-q-B"}
  pf{-1.5 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-cb-B"}
  pf{-1.5 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-cw-B"}
  pf{-1.5 ASL 3} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-cl-B"}
  pf{-1.5 ASL 3.5} : !CheckEq{Peek.l(&gf),$C00000C4,"pf-asl-cf-cf-B"}
  pf{vb ASR nb} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-b-B"}
  pf{vb ASR nw} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-w-B"}
  pf{vb ASR nl} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-l-B"}
  pf{vb ASR nq} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-q-B"}
  pf{vb ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-cb-B"}
  pf{vb ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-cw-B"}
  pf{vb ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-cl-B"}
  pf{vb ASR 3.5} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-b-cf-B"}
  pf{vw ASR nb} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-b-B"}
  pf{vw ASR nw} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-w-B"}
  pf{vw ASR nl} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-l-B"}
  pf{vw ASR nq} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-q-B"}
  pf{vw ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-cb-B"}
  pf{vw ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-cw-B"}
  pf{vw ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-cl-B"}
  pf{vw ASR 3.5} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-w-cf-B"}
  pf{vl ASR nb} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-b-B"}
  pf{vl ASR nw} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-w-B"}
  pf{vl ASR nl} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-l-B"}
  pf{vl ASR nq} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-q-B"}
  pf{vl ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-cb-B"}
  pf{vl ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-cw-B"}
  pf{vl ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-cl-B"}
  pf{vl ASR 3.5} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-l-cf-B"}
  pf{vq ASR nb} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-b-B"}
  pf{vq ASR nw} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-w-B"}
  pf{vq ASR nl} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-l-B"}
  pf{vq ASR nq} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-q-B"}
  pf{vq ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-cb-B"}
  pf{vq ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-cw-B"}
  pf{vq ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-cl-B"}
  pf{vq ASR 3.5} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-q-cf-B"}
  pf{-3 ASR nb} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-b-B"}
  pf{-3 ASR nw} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-w-B"}
  pf{-3 ASR nl} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-l-B"}
  pf{-3 ASR nq} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-q-B"}
  pf{-3 ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-cb-B"}
  pf{-3 ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-cw-B"}
  pf{-3 ASR 3} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-cl-B"}
  pf{-3 ASR 3.5} : !CheckEq{Peek.l(&gf),$800000C1,"pf-asr-cb-cf-B"}
  pf{-1000 ASR nb} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-b-B"}
  pf{-1000 ASR nw} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-w-B"}
  pf{-1000 ASR nl} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-l-B"}
  pf{-1000 ASR nq} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-q-B"}
  pf{-1000 ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-cb-B"}
  pf{-1000 ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-cw-B"}
  pf{-1000 ASR 3} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-cl-B"}
  pf{-1000 ASR 3.5} : !CheckEq{Peek.l(&gf),$FA0000C7,"pf-asr-cw-cf-B"}
  pf{-100000 ASR nb} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-b-B"}
  pf{-100000 ASR nw} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-w-B"}
  pf{-100000 ASR nl} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-l-B"}
  pf{-100000 ASR nq} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-q-B"}
  pf{-100000 ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-cb-B"}
  pf{-100000 ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-cw-B"}
  pf{-100000 ASR 3} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-cl-B"}
  pf{-100000 ASR 3.5} : !CheckEq{Peek.l(&gf),$C35000CE,"pf-asr-cl-cf-B"}
  pf{-1.5 ASR nb} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-b-B"}
  pf{-1.5 ASR nw} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-w-B"}
  pf{-1.5 ASR nl} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-l-B"}
  pf{-1.5 ASR nq} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-q-B"}
  pf{-1.5 ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-cb-B"}
  pf{-1.5 ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-cw-B"}
  pf{-1.5 ASR 3} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-cl-B"}
  pf{-1.5 ASR 3.5} : !CheckEq{Peek.l(&gf),$C00000BE,"pf-asr-cf-cf-B"}
!EndTestCase
