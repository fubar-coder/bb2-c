; compiler-expr-1235-df-b-now-01 (#1235) - expression matrix: named
; cells, context df, value set B, 456 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the source compiles and each cell has the value of the rework's rules
; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the original refuses a cell of
; it (Illegal Operator for Type), so nothing runs: the declared deviations.
; cells: df-not-b-B df-not-w-B df-not-l-B df-not-q-B df-not-cb-B
; cells: df-not-cw-B df-not-cl-B df-not-cf-B df-and-b-b-B df-and-b-w-B
; cells: df-and-b-l-B df-and-b-q-B df-and-b-cb-B df-and-b-cw-B
; cells: df-and-b-cl-B df-and-b-cf-B df-and-w-b-B df-and-w-w-B
; cells: df-and-w-l-B df-and-w-q-B df-and-w-cb-B df-and-w-cw-B
; cells: df-and-w-cl-B df-and-w-cf-B df-and-l-b-B df-and-l-w-B
; cells: df-and-l-l-B df-and-l-q-B df-and-l-cb-B df-and-l-cw-B
; cells: df-and-l-cl-B df-and-l-cf-B df-and-q-b-B df-and-q-w-B
; cells: df-and-q-l-B df-and-q-q-B df-and-q-cb-B df-and-q-cw-B
; cells: df-and-q-cl-B df-and-q-cf-B df-and-cb-b-B df-and-cb-w-B
; cells: df-and-cb-l-B df-and-cb-q-B df-and-cb-cb-B df-and-cb-cw-B
; cells: df-and-cb-cl-B df-and-cb-cf-B df-and-cw-b-B df-and-cw-w-B
; cells: df-and-cw-l-B df-and-cw-q-B df-and-cw-cb-B df-and-cw-cw-B
; cells: df-and-cw-cl-B df-and-cw-cf-B df-and-cl-b-B df-and-cl-w-B
; cells: df-and-cl-l-B df-and-cl-q-B df-and-cl-cb-B df-and-cl-cw-B
; cells: df-and-cl-cl-B df-and-cl-cf-B df-and-cf-b-B df-and-cf-w-B
; cells: df-and-cf-l-B df-and-cf-q-B df-and-cf-cb-B df-and-cf-cw-B
; cells: df-and-cf-cl-B df-and-cf-cf-B df-or-b-b-B df-or-b-w-B
; cells: df-or-b-l-B df-or-b-q-B df-or-b-cb-B df-or-b-cw-B df-or-b-cl-B
; cells: df-or-b-cf-B df-or-w-b-B df-or-w-w-B df-or-w-l-B df-or-w-q-B
; cells: df-or-w-cb-B df-or-w-cw-B df-or-w-cl-B df-or-w-cf-B df-or-l-b-B
; cells: df-or-l-w-B df-or-l-l-B df-or-l-q-B df-or-l-cb-B df-or-l-cw-B
; cells: df-or-l-cl-B df-or-l-cf-B df-or-q-b-B df-or-q-w-B df-or-q-l-B
; cells: df-or-q-q-B df-or-q-cb-B df-or-q-cw-B df-or-q-cl-B df-or-q-cf-B
; cells: df-or-cb-b-B df-or-cb-w-B df-or-cb-l-B df-or-cb-q-B
; cells: df-or-cb-cb-B df-or-cb-cw-B df-or-cb-cl-B df-or-cb-cf-B
; cells: df-or-cw-b-B df-or-cw-w-B df-or-cw-l-B df-or-cw-q-B
; cells: df-or-cw-cb-B df-or-cw-cw-B df-or-cw-cl-B df-or-cw-cf-B
; cells: df-or-cl-b-B df-or-cl-w-B df-or-cl-l-B df-or-cl-q-B
; cells: df-or-cl-cb-B df-or-cl-cw-B df-or-cl-cl-B df-or-cl-cf-B
; cells: df-or-cf-b-B df-or-cf-w-B df-or-cf-l-B df-or-cf-q-B
; cells: df-or-cf-cb-B df-or-cf-cw-B df-or-cf-cl-B df-or-cf-cf-B
; cells: df-eor-b-b-B df-eor-b-w-B df-eor-b-l-B df-eor-b-q-B
; cells: df-eor-b-cb-B df-eor-b-cw-B df-eor-b-cl-B df-eor-b-cf-B
; cells: df-eor-w-b-B df-eor-w-w-B df-eor-w-l-B df-eor-w-q-B
; cells: df-eor-w-cb-B df-eor-w-cw-B df-eor-w-cl-B df-eor-w-cf-B
; cells: df-eor-l-b-B df-eor-l-w-B df-eor-l-l-B df-eor-l-q-B
; cells: df-eor-l-cb-B df-eor-l-cw-B df-eor-l-cl-B df-eor-l-cf-B
; cells: df-eor-q-b-B df-eor-q-w-B df-eor-q-l-B df-eor-q-q-B
; cells: df-eor-q-cb-B df-eor-q-cw-B df-eor-q-cl-B df-eor-q-cf-B
; cells: df-eor-cb-b-B df-eor-cb-w-B df-eor-cb-l-B df-eor-cb-q-B
; cells: df-eor-cb-cb-B df-eor-cb-cw-B df-eor-cb-cl-B df-eor-cb-cf-B
; cells: df-eor-cw-b-B df-eor-cw-w-B df-eor-cw-l-B df-eor-cw-q-B
; cells: df-eor-cw-cb-B df-eor-cw-cw-B df-eor-cw-cl-B df-eor-cw-cf-B
; cells: df-eor-cl-b-B df-eor-cl-w-B df-eor-cl-l-B df-eor-cl-q-B
; cells: df-eor-cl-cb-B df-eor-cl-cw-B df-eor-cl-cl-B df-eor-cl-cf-B
; cells: df-eor-cf-b-B df-eor-cf-w-B df-eor-cf-l-B df-eor-cf-q-B
; cells: df-eor-cf-cb-B df-eor-cf-cw-B df-eor-cf-cl-B df-eor-cf-cf-B
; cells: df-lsl-b-b-B df-lsl-b-w-B df-lsl-b-l-B df-lsl-b-q-B
; cells: df-lsl-b-cb-B df-lsl-b-cw-B df-lsl-b-cl-B df-lsl-b-cf-B
; cells: df-lsl-w-b-B df-lsl-w-w-B df-lsl-w-l-B df-lsl-w-q-B
; cells: df-lsl-w-cb-B df-lsl-w-cw-B df-lsl-w-cl-B df-lsl-w-cf-B
; cells: df-lsl-l-b-B df-lsl-l-w-B df-lsl-l-l-B df-lsl-l-q-B
; cells: df-lsl-l-cb-B df-lsl-l-cw-B df-lsl-l-cl-B df-lsl-l-cf-B
; cells: df-lsl-q-b-B df-lsl-q-w-B df-lsl-q-l-B df-lsl-q-q-B
; cells: df-lsl-q-cb-B df-lsl-q-cw-B df-lsl-q-cl-B df-lsl-q-cf-B
; cells: df-lsl-cb-b-B df-lsl-cb-w-B df-lsl-cb-l-B df-lsl-cb-q-B
; cells: df-lsl-cb-cb-B df-lsl-cb-cw-B df-lsl-cb-cl-B df-lsl-cb-cf-B
; cells: df-lsl-cw-b-B df-lsl-cw-w-B df-lsl-cw-l-B df-lsl-cw-q-B
; cells: df-lsl-cw-cb-B df-lsl-cw-cw-B df-lsl-cw-cl-B df-lsl-cw-cf-B
; cells: df-lsl-cl-b-B df-lsl-cl-w-B df-lsl-cl-l-B df-lsl-cl-q-B
; cells: df-lsl-cl-cb-B df-lsl-cl-cw-B df-lsl-cl-cl-B df-lsl-cl-cf-B
; cells: df-lsl-cf-b-B df-lsl-cf-w-B df-lsl-cf-l-B df-lsl-cf-q-B
; cells: df-lsl-cf-cb-B df-lsl-cf-cw-B df-lsl-cf-cl-B df-lsl-cf-cf-B
; cells: df-lsr-b-b-B df-lsr-b-w-B df-lsr-b-l-B df-lsr-b-q-B
; cells: df-lsr-b-cb-B df-lsr-b-cw-B df-lsr-b-cl-B df-lsr-b-cf-B
; cells: df-lsr-w-b-B df-lsr-w-w-B df-lsr-w-l-B df-lsr-w-q-B
; cells: df-lsr-w-cb-B df-lsr-w-cw-B df-lsr-w-cl-B df-lsr-w-cf-B
; cells: df-lsr-l-b-B df-lsr-l-w-B df-lsr-l-l-B df-lsr-l-q-B
; cells: df-lsr-l-cb-B df-lsr-l-cw-B df-lsr-l-cl-B df-lsr-l-cf-B
; cells: df-lsr-q-b-B df-lsr-q-w-B df-lsr-q-l-B df-lsr-q-q-B
; cells: df-lsr-q-cb-B df-lsr-q-cw-B df-lsr-q-cl-B df-lsr-q-cf-B
; cells: df-lsr-cb-b-B df-lsr-cb-w-B df-lsr-cb-l-B df-lsr-cb-q-B
; cells: df-lsr-cb-cb-B df-lsr-cb-cw-B df-lsr-cb-cl-B df-lsr-cb-cf-B
; cells: df-lsr-cw-b-B df-lsr-cw-w-B df-lsr-cw-l-B df-lsr-cw-q-B
; cells: df-lsr-cw-cb-B df-lsr-cw-cw-B df-lsr-cw-cl-B df-lsr-cw-cf-B
; cells: df-lsr-cl-b-B df-lsr-cl-w-B df-lsr-cl-l-B df-lsr-cl-q-B
; cells: df-lsr-cl-cb-B df-lsr-cl-cw-B df-lsr-cl-cl-B df-lsr-cl-cf-B
; cells: df-lsr-cf-b-B df-lsr-cf-w-B df-lsr-cf-l-B df-lsr-cf-q-B
; cells: df-lsr-cf-cb-B df-lsr-cf-cw-B df-lsr-cf-cl-B df-lsr-cf-cf-B
; cells: df-asl-b-b-B df-asl-b-w-B df-asl-b-l-B df-asl-b-q-B
; cells: df-asl-b-cb-B df-asl-b-cw-B df-asl-b-cl-B df-asl-b-cf-B
; cells: df-asl-w-b-B df-asl-w-w-B df-asl-w-l-B df-asl-w-q-B
; cells: df-asl-w-cb-B df-asl-w-cw-B df-asl-w-cl-B df-asl-w-cf-B
; cells: df-asl-l-b-B df-asl-l-w-B df-asl-l-l-B df-asl-l-q-B
; cells: df-asl-l-cb-B df-asl-l-cw-B df-asl-l-cl-B df-asl-l-cf-B
; cells: df-asl-q-b-B df-asl-q-w-B df-asl-q-l-B df-asl-q-q-B
; cells: df-asl-q-cb-B df-asl-q-cw-B df-asl-q-cl-B df-asl-q-cf-B
; cells: df-asl-cb-b-B df-asl-cb-w-B df-asl-cb-l-B df-asl-cb-q-B
; cells: df-asl-cb-cb-B df-asl-cb-cw-B df-asl-cb-cl-B df-asl-cb-cf-B
; cells: df-asl-cw-b-B df-asl-cw-w-B df-asl-cw-l-B df-asl-cw-q-B
; cells: df-asl-cw-cb-B df-asl-cw-cw-B df-asl-cw-cl-B df-asl-cw-cf-B
; cells: df-asl-cl-b-B df-asl-cl-w-B df-asl-cl-l-B df-asl-cl-q-B
; cells: df-asl-cl-cb-B df-asl-cl-cw-B df-asl-cl-cl-B df-asl-cl-cf-B
; cells: df-asl-cf-b-B df-asl-cf-w-B df-asl-cf-l-B df-asl-cf-q-B
; cells: df-asl-cf-cb-B df-asl-cf-cw-B df-asl-cf-cl-B df-asl-cf-cf-B
; cells: df-asr-b-b-B df-asr-b-w-B df-asr-b-l-B df-asr-b-q-B
; cells: df-asr-b-cb-B df-asr-b-cw-B df-asr-b-cl-B df-asr-b-cf-B
; cells: df-asr-w-b-B df-asr-w-w-B df-asr-w-l-B df-asr-w-q-B
; cells: df-asr-w-cb-B df-asr-w-cw-B df-asr-w-cl-B df-asr-w-cf-B
; cells: df-asr-l-b-B df-asr-l-w-B df-asr-l-l-B df-asr-l-q-B
; cells: df-asr-l-cb-B df-asr-l-cw-B df-asr-l-cl-B df-asr-l-cf-B
; cells: df-asr-q-b-B df-asr-q-w-B df-asr-q-l-B df-asr-q-q-B
; cells: df-asr-q-cb-B df-asr-q-cw-B df-asr-q-cl-B df-asr-q-cf-B
; cells: df-asr-cb-b-B df-asr-cb-w-B df-asr-cb-l-B df-asr-cb-q-B
; cells: df-asr-cb-cb-B df-asr-cb-cw-B df-asr-cb-cl-B df-asr-cb-cf-B
; cells: df-asr-cw-b-B df-asr-cw-w-B df-asr-cw-l-B df-asr-cw-q-B
; cells: df-asr-cw-cb-B df-asr-cw-cw-B df-asr-cw-cl-B df-asr-cw-cf-B
; cells: df-asr-cl-b-B df-asr-cl-w-B df-asr-cl-l-B df-asr-cl-q-B
; cells: df-asr-cl-cb-B df-asr-cl-cw-B df-asr-cl-cl-B df-asr-cl-cf-B
; cells: df-asr-cf-b-B df-asr-cf-w-B df-asr-cf-l-B df-asr-cf-q-B
; cells: df-asr-cf-cb-B df-asr-cf-cw-B df-asr-cf-cl-B df-asr-cf-cf-B
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
!TestCase{cells}
  vb.b=-3 : vw.w=-1000 : vl.l=-100000 : vq.q=-1.5
  nb.b=3 : nw.w=3 : nl.l=3 : nq.q=3
  rf.f=0
  rf=NOT vb : !CheckEq{Peek.l(&rf),$80000042,"df-not-b-B"}
  rf=NOT vw : !CheckEq{Peek.l(&rf),$F9C0004A,"df-not-w-B"}
  rf=NOT vl : !CheckEq{Peek.l(&rf),$C34F8051,"df-not-l-B"}
  rf=NOT vq : !CheckEq{Peek.l(&rf),$80000041,"df-not-q-B"}
  rf=NOT -3 : !CheckEq{Peek.l(&rf),$80000042,"df-not-cb-B"}
  rf=NOT -1000 : !CheckEq{Peek.l(&rf),$F9C0004A,"df-not-cw-B"}
  rf=NOT -100000 : !CheckEq{Peek.l(&rf),$C34F8051,"df-not-cl-B"}
  rf=NOT -1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-not-cf-B"}
  rf=vb AND vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-and-b-b-B"}
  rf=vb AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-b-w-B"}
  rf=vb AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-b-l-B"}
  rf=vb AND vq : !CheckEq{Peek.l(&rf),$800000C3,"df-and-b-q-B"}
  rf=vb AND -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-and-b-cb-B"}
  rf=vb AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-b-cw-B"}
  rf=vb AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-b-cl-B"}
  rf=vb AND -1.5 : !CheckEq{Peek.l(&rf),$800000C3,"df-and-b-cf-B"}
  rf=vw AND vb : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-b-B"}
  rf=vw AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-w-B"}
  rf=vw AND vl : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-w-l-B"}
  rf=vw AND vq : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-q-B"}
  rf=vw AND -3 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-cb-B"}
  rf=vw AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-cw-B"}
  rf=vw AND -100000 : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-w-cl-B"}
  rf=vw AND -1.5 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-w-cf-B"}
  rf=vl AND vb : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-b-B"}
  rf=vl AND vw : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-l-w-B"}
  rf=vl AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-l-B"}
  rf=vl AND vq : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-q-B"}
  rf=vl AND -3 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-cb-B"}
  rf=vl AND -1000 : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-l-cw-B"}
  rf=vl AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-cl-B"}
  rf=vl AND -1.5 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-l-cf-B"}
  rf=vq AND vb : !CheckEq{Peek.l(&rf),$800000C3,"df-and-q-b-B"}
  rf=vq AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-q-w-B"}
  rf=vq AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-q-l-B"}
  rf=vq AND vq : !CheckEq{Peek.l(&rf),$800000C2,"df-and-q-q-B"}
  rf=vq AND -3 : !CheckEq{Peek.l(&rf),$800000C3,"df-and-q-cb-B"}
  rf=vq AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-q-cw-B"}
  rf=vq AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-q-cl-B"}
  rf=vq AND -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-and-q-cf-B"}
  rf=-3 AND vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-and-cb-b-B"}
  rf=-3 AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cb-w-B"}
  rf=-3 AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cb-l-B"}
  rf=-3 AND vq : !CheckEq{Peek.l(&rf),$800000C3,"df-and-cb-q-B"}
  rf=-3 AND -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-and-cb-cb-B"}
  rf=-3 AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cb-cw-B"}
  rf=-3 AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cb-cl-B"}
  rf=-3 AND -1.5 : !CheckEq{Peek.l(&rf),$800000C3,"df-and-cb-cf-B"}
  rf=-1000 AND vb : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-b-B"}
  rf=-1000 AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-w-B"}
  rf=-1000 AND vl : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-cw-l-B"}
  rf=-1000 AND vq : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-q-B"}
  rf=-1000 AND -3 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-cb-B"}
  rf=-1000 AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-cw-B"}
  rf=-1000 AND -100000 : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-cw-cl-B"}
  rf=-1000 AND -1.5 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cw-cf-B"}
  rf=-100000 AND vb : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-b-B"}
  rf=-100000 AND vw : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-cl-w-B"}
  rf=-100000 AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-l-B"}
  rf=-100000 AND vq : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-q-B"}
  rf=-100000 AND -3 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-cb-B"}
  rf=-100000 AND -1000 : !CheckEq{Peek.l(&rf),$C40000D1,"df-and-cl-cw-B"}
  rf=-100000 AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-cl-B"}
  rf=-100000 AND -1.5 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cl-cf-B"}
  rf=-1.5 AND vb : !CheckEq{Peek.l(&rf),$800000C3,"df-and-cf-b-B"}
  rf=-1.5 AND vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cf-w-B"}
  rf=-1.5 AND vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cf-l-B"}
  rf=-1.5 AND vq : !CheckEq{Peek.l(&rf),$800000C2,"df-and-cf-q-B"}
  rf=-1.5 AND -3 : !CheckEq{Peek.l(&rf),$800000C3,"df-and-cf-cb-B"}
  rf=-1.5 AND -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-and-cf-cw-B"}
  rf=-1.5 AND -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-and-cf-cl-B"}
  rf=-1.5 AND -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-and-cf-cf-B"}
  rf=vb OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-b-B"}
  rf=vb OR vw : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-w-B"}
  rf=vb OR vl : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-l-B"}
  rf=vb OR vq : !CheckEq{Peek.l(&rf),$800000C1,"df-or-b-q-B"}
  rf=vb OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-cb-B"}
  rf=vb OR -1000 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-cw-B"}
  rf=vb OR -100000 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-b-cl-B"}
  rf=vb OR -1.5 : !CheckEq{Peek.l(&rf),$800000C1,"df-or-b-cf-B"}
  rf=vw OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-w-b-B"}
  rf=vw OR vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-or-w-w-B"}
  rf=vw OR vl : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-w-l-B"}
  rf=vw OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-w-q-B"}
  rf=vw OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-w-cb-B"}
  rf=vw OR -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-or-w-cw-B"}
  rf=vw OR -100000 : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-w-cl-B"}
  rf=vw OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-w-cf-B"}
  rf=vl OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-l-b-B"}
  rf=vl OR vw : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-l-w-B"}
  rf=vl OR vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-or-l-l-B"}
  rf=vl OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-l-q-B"}
  rf=vl OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-l-cb-B"}
  rf=vl OR -1000 : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-l-cw-B"}
  rf=vl OR -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-or-l-cl-B"}
  rf=vl OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-l-cf-B"}
  rf=vq OR vb : !CheckEq{Peek.l(&rf),$800000C1,"df-or-q-b-B"}
  rf=vq OR vw : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-w-B"}
  rf=vq OR vl : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-l-B"}
  rf=vq OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-q-B"}
  rf=vq OR -3 : !CheckEq{Peek.l(&rf),$800000C1,"df-or-q-cb-B"}
  rf=vq OR -1000 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-cw-B"}
  rf=vq OR -100000 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-cl-B"}
  rf=vq OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-q-cf-B"}
  rf=-3 OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-b-B"}
  rf=-3 OR vw : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-w-B"}
  rf=-3 OR vl : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-l-B"}
  rf=-3 OR vq : !CheckEq{Peek.l(&rf),$800000C1,"df-or-cb-q-B"}
  rf=-3 OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-cb-B"}
  rf=-3 OR -1000 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-cw-B"}
  rf=-3 OR -100000 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cb-cl-B"}
  rf=-3 OR -1.5 : !CheckEq{Peek.l(&rf),$800000C1,"df-or-cb-cf-B"}
  rf=-1000 OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cw-b-B"}
  rf=-1000 OR vw : !CheckEq{Peek.l(&rf),$FA0000CA,"df-or-cw-w-B"}
  rf=-1000 OR vl : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-cw-l-B"}
  rf=-1000 OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cw-q-B"}
  rf=-1000 OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cw-cb-B"}
  rf=-1000 OR -1000 : !CheckEq{Peek.l(&rf),$FA0000CA,"df-or-cw-cw-B"}
  rf=-1000 OR -100000 : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-cw-cl-B"}
  rf=-1000 OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cw-cf-B"}
  rf=-100000 OR vb : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cl-b-B"}
  rf=-100000 OR vw : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-cl-w-B"}
  rf=-100000 OR vl : !CheckEq{Peek.l(&rf),$C35000D1,"df-or-cl-l-B"}
  rf=-100000 OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cl-q-B"}
  rf=-100000 OR -3 : !CheckEq{Peek.l(&rf),$C00000C2,"df-or-cl-cb-B"}
  rf=-100000 OR -1000 : !CheckEq{Peek.l(&rf),$A20000CA,"df-or-cl-cw-B"}
  rf=-100000 OR -100000 : !CheckEq{Peek.l(&rf),$C35000D1,"df-or-cl-cl-B"}
  rf=-100000 OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cl-cf-B"}
  rf=-1.5 OR vb : !CheckEq{Peek.l(&rf),$800000C1,"df-or-cf-b-B"}
  rf=-1.5 OR vw : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-w-B"}
  rf=-1.5 OR vl : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-l-B"}
  rf=-1.5 OR vq : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-q-B"}
  rf=-1.5 OR -3 : !CheckEq{Peek.l(&rf),$800000C1,"df-or-cf-cb-B"}
  rf=-1.5 OR -1000 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-cw-B"}
  rf=-1.5 OR -100000 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-cl-B"}
  rf=-1.5 OR -1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-or-cf-cf-B"}
  rf=vb EOR vb : !CheckEq{Peek.l(&rf),$00000000,"df-eor-b-b-B"}
  rf=vb EOR vw : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-b-w-B"}
  rf=vb EOR vl : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-b-l-B"}
  rf=vb EOR vq : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-b-q-B"}
  rf=vb EOR -3 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-b-cb-B"}
  rf=vb EOR -1000 : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-b-cw-B"}
  rf=vb EOR -100000 : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-b-cl-B"}
  rf=vb EOR -1.5 : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-b-cf-B"}
  rf=vw EOR vb : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-w-b-B"}
  rf=vw EOR vw : !CheckEq{Peek.l(&rf),$00000000,"df-eor-w-w-B"}
  rf=vw EOR vl : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-w-l-B"}
  rf=vw EOR vq : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-w-q-B"}
  rf=vw EOR -3 : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-w-cb-B"}
  rf=vw EOR -1000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-w-cw-B"}
  rf=vw EOR -100000 : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-w-cl-B"}
  rf=vw EOR -1.5 : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-w-cf-B"}
  rf=vl EOR vb : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-l-b-B"}
  rf=vl EOR vw : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-l-w-B"}
  rf=vl EOR vl : !CheckEq{Peek.l(&rf),$00000000,"df-eor-l-l-B"}
  rf=vl EOR vq : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-l-q-B"}
  rf=vl EOR -3 : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-l-cb-B"}
  rf=vl EOR -1000 : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-l-cw-B"}
  rf=vl EOR -100000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-l-cl-B"}
  rf=vl EOR -1.5 : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-l-cf-B"}
  rf=vq EOR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-q-b-B"}
  rf=vq EOR vw : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-q-w-B"}
  rf=vq EOR vl : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-q-l-B"}
  rf=vq EOR vq : !CheckEq{Peek.l(&rf),$00000000,"df-eor-q-q-B"}
  rf=vq EOR -3 : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-q-cb-B"}
  rf=vq EOR -1000 : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-q-cw-B"}
  rf=vq EOR -100000 : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-q-cl-B"}
  rf=vq EOR -1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-q-cf-B"}
  rf=-3 EOR vb : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cb-b-B"}
  rf=-3 EOR vw : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-cb-w-B"}
  rf=-3 EOR vl : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-cb-l-B"}
  rf=-3 EOR vq : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-cb-q-B"}
  rf=-3 EOR -3 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cb-cb-B"}
  rf=-3 EOR -1000 : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-cb-cw-B"}
  rf=-3 EOR -100000 : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-cb-cl-B"}
  rf=-3 EOR -1.5 : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-cb-cf-B"}
  rf=-1000 EOR vb : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-cw-b-B"}
  rf=-1000 EOR vw : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cw-w-B"}
  rf=-1000 EOR vl : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-cw-l-B"}
  rf=-1000 EOR vq : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-cw-q-B"}
  rf=-1000 EOR -3 : !CheckEq{Peek.l(&rf),$F940004A,"df-eor-cw-cb-B"}
  rf=-1000 EOR -1000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cw-cw-B"}
  rf=-1000 EOR -100000 : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-cw-cl-B"}
  rf=-1000 EOR -1.5 : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-cw-cf-B"}
  rf=-100000 EOR vb : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-cl-b-B"}
  rf=-100000 EOR vw : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-cl-w-B"}
  rf=-100000 EOR vl : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cl-l-B"}
  rf=-100000 EOR vq : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-cl-q-B"}
  rf=-100000 EOR -3 : !CheckEq{Peek.l(&rf),$C34E8051,"df-eor-cl-cb-B"}
  rf=-100000 EOR -1000 : !CheckEq{Peek.l(&rf),$C2BC0051,"df-eor-cl-cw-B"}
  rf=-100000 EOR -100000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cl-cl-B"}
  rf=-100000 EOR -1.5 : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-cl-cf-B"}
  rf=-1.5 EOR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-cf-b-B"}
  rf=-1.5 EOR vw : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-cf-w-B"}
  rf=-1.5 EOR vl : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-cf-l-B"}
  rf=-1.5 EOR vq : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cf-q-B"}
  rf=-1.5 EOR -3 : !CheckEq{Peek.l(&rf),$C0000042,"df-eor-cf-cb-B"}
  rf=-1.5 EOR -1000 : !CheckEq{Peek.l(&rf),$F980004A,"df-eor-cf-cw-B"}
  rf=-1.5 EOR -100000 : !CheckEq{Peek.l(&rf),$C34F0051,"df-eor-cf-cl-B"}
  rf=-1.5 EOR -1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cf-cf-B"}
  rf=vb LSL nb : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-b-B"}
  rf=vb LSL nw : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-w-B"}
  rf=vb LSL nl : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-l-B"}
  rf=vb LSL nq : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-q-B"}
  rf=vb LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-cb-B"}
  rf=vb LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-cw-B"}
  rf=vb LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-cl-B"}
  rf=vb LSL 3.5 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-b-cf-B"}
  rf=vw LSL nb : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-b-B"}
  rf=vw LSL nw : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-w-B"}
  rf=vw LSL nl : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-l-B"}
  rf=vw LSL nq : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-q-B"}
  rf=vw LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-cb-B"}
  rf=vw LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-cw-B"}
  rf=vw LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-cl-B"}
  rf=vw LSL 3.5 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-w-cf-B"}
  rf=vl LSL nb : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-b-B"}
  rf=vl LSL nw : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-w-B"}
  rf=vl LSL nl : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-l-B"}
  rf=vl LSL nq : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-q-B"}
  rf=vl LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-cb-B"}
  rf=vl LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-cw-B"}
  rf=vl LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-cl-B"}
  rf=vl LSL 3.5 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-l-cf-B"}
  rf=vq LSL nb : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-b-B"}
  rf=vq LSL nw : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-w-B"}
  rf=vq LSL nl : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-l-B"}
  rf=vq LSL nq : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-q-B"}
  rf=vq LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-cb-B"}
  rf=vq LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-cw-B"}
  rf=vq LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-cl-B"}
  rf=vq LSL 3.5 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-q-cf-B"}
  rf=-3 LSL nb : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-b-B"}
  rf=-3 LSL nw : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-w-B"}
  rf=-3 LSL nl : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-l-B"}
  rf=-3 LSL nq : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-q-B"}
  rf=-3 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-cb-B"}
  rf=-3 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-cw-B"}
  rf=-3 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-cl-B"}
  rf=-3 LSL 3.5 : !CheckEq{Peek.l(&rf),$C00000C5,"df-lsl-cb-cf-B"}
  rf=-1000 LSL nb : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-b-B"}
  rf=-1000 LSL nw : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-w-B"}
  rf=-1000 LSL nl : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-l-B"}
  rf=-1000 LSL nq : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-q-B"}
  rf=-1000 LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-cb-B"}
  rf=-1000 LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-cw-B"}
  rf=-1000 LSL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-cl-B"}
  rf=-1000 LSL 3.5 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-lsl-cw-cf-B"}
  rf=-100000 LSL nb : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-b-B"}
  rf=-100000 LSL nw : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-w-B"}
  rf=-100000 LSL nl : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-l-B"}
  rf=-100000 LSL nq : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-q-B"}
  rf=-100000 LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-cb-B"}
  rf=-100000 LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-cw-B"}
  rf=-100000 LSL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-cl-B"}
  rf=-100000 LSL 3.5 : !CheckEq{Peek.l(&rf),$C35000D4,"df-lsl-cl-cf-B"}
  rf=-1.5 LSL nb : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-b-B"}
  rf=-1.5 LSL nw : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-w-B"}
  rf=-1.5 LSL nl : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-l-B"}
  rf=-1.5 LSL nq : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-q-B"}
  rf=-1.5 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-cb-B"}
  rf=-1.5 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-cw-B"}
  rf=-1.5 LSL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-cl-B"}
  rf=-1.5 LSL 3.5 : !CheckEq{Peek.l(&rf),$C00000C4,"df-lsl-cf-cf-B"}
  rf=vb LSR nb : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-b-B"}
  rf=vb LSR nw : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-w-B"}
  rf=vb LSR nl : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-l-B"}
  rf=vb LSR nq : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-q-B"}
  rf=vb LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-cb-B"}
  rf=vb LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-cw-B"}
  rf=vb LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-cl-B"}
  rf=vb LSR 3.5 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-b-cf-B"}
  rf=vw LSR nb : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-b-B"}
  rf=vw LSR nw : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-w-B"}
  rf=vw LSR nl : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-l-B"}
  rf=vw LSR nq : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-q-B"}
  rf=vw LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-cb-B"}
  rf=vw LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-cw-B"}
  rf=vw LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-cl-B"}
  rf=vw LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-w-cf-B"}
  rf=vl LSR nb : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-b-B"}
  rf=vl LSR nw : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-w-B"}
  rf=vl LSR nl : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-l-B"}
  rf=vl LSR nq : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-q-B"}
  rf=vl LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-cb-B"}
  rf=vl LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-cw-B"}
  rf=vl LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-cl-B"}
  rf=vl LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-l-cf-B"}
  rf=vq LSR nb : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-b-B"}
  rf=vq LSR nw : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-w-B"}
  rf=vq LSR nl : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-l-B"}
  rf=vq LSR nq : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-q-B"}
  rf=vq LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-cb-B"}
  rf=vq LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-cw-B"}
  rf=vq LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-cl-B"}
  rf=vq LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-q-cf-B"}
  rf=-3 LSR nb : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-b-B"}
  rf=-3 LSR nw : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-w-B"}
  rf=-3 LSR nl : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-l-B"}
  rf=-3 LSR nq : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-q-B"}
  rf=-3 LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-cb-B"}
  rf=-3 LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-cw-B"}
  rf=-3 LSR 3 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-cl-B"}
  rf=-3 LSR 3.5 : !CheckEq{Peek.l(&rf),$8000005E,"df-lsr-cb-cf-B"}
  rf=-1000 LSR nb : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-b-B"}
  rf=-1000 LSR nw : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-w-B"}
  rf=-1000 LSR nl : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-l-B"}
  rf=-1000 LSR nq : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-q-B"}
  rf=-1000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-cb-B"}
  rf=-1000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-cw-B"}
  rf=-1000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-cl-B"}
  rf=-1000 LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFFFC5D,"df-lsr-cw-cf-B"}
  rf=-100000 LSR nb : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-b-B"}
  rf=-100000 LSR nw : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-w-B"}
  rf=-100000 LSR nl : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-l-B"}
  rf=-100000 LSR nq : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-q-B"}
  rf=-100000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-cb-B"}
  rf=-100000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-cw-B"}
  rf=-100000 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-cl-B"}
  rf=-100000 LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFE795D,"df-lsr-cl-cf-B"}
  rf=-1.5 LSR nb : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-b-B"}
  rf=-1.5 LSR nw : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-w-B"}
  rf=-1.5 LSR nl : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-l-B"}
  rf=-1.5 LSR nq : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-q-B"}
  rf=-1.5 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-cb-B"}
  rf=-1.5 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-cw-B"}
  rf=-1.5 LSR 3 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-cl-B"}
  rf=-1.5 LSR 3.5 : !CheckEq{Peek.l(&rf),$FFFE804D,"df-lsr-cf-cf-B"}
  rf=vb ASL nb : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-b-B"}
  rf=vb ASL nw : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-w-B"}
  rf=vb ASL nl : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-l-B"}
  rf=vb ASL nq : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-q-B"}
  rf=vb ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-cb-B"}
  rf=vb ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-cw-B"}
  rf=vb ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-cl-B"}
  rf=vb ASL 3.5 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-b-cf-B"}
  rf=vw ASL nb : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-b-B"}
  rf=vw ASL nw : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-w-B"}
  rf=vw ASL nl : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-l-B"}
  rf=vw ASL nq : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-q-B"}
  rf=vw ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-cb-B"}
  rf=vw ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-cw-B"}
  rf=vw ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-cl-B"}
  rf=vw ASL 3.5 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-w-cf-B"}
  rf=vl ASL nb : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-b-B"}
  rf=vl ASL nw : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-w-B"}
  rf=vl ASL nl : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-l-B"}
  rf=vl ASL nq : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-q-B"}
  rf=vl ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-cb-B"}
  rf=vl ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-cw-B"}
  rf=vl ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-cl-B"}
  rf=vl ASL 3.5 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-l-cf-B"}
  rf=vq ASL nb : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-b-B"}
  rf=vq ASL nw : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-w-B"}
  rf=vq ASL nl : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-l-B"}
  rf=vq ASL nq : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-q-B"}
  rf=vq ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-cb-B"}
  rf=vq ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-cw-B"}
  rf=vq ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-cl-B"}
  rf=vq ASL 3.5 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-q-cf-B"}
  rf=-3 ASL nb : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-b-B"}
  rf=-3 ASL nw : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-w-B"}
  rf=-3 ASL nl : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-l-B"}
  rf=-3 ASL nq : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-q-B"}
  rf=-3 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-cb-B"}
  rf=-3 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-cw-B"}
  rf=-3 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-cl-B"}
  rf=-3 ASL 3.5 : !CheckEq{Peek.l(&rf),$C00000C5,"df-asl-cb-cf-B"}
  rf=-1000 ASL nb : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-b-B"}
  rf=-1000 ASL nw : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-w-B"}
  rf=-1000 ASL nl : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-l-B"}
  rf=-1000 ASL nq : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-q-B"}
  rf=-1000 ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-cb-B"}
  rf=-1000 ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-cw-B"}
  rf=-1000 ASL 3 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-cl-B"}
  rf=-1000 ASL 3.5 : !CheckEq{Peek.l(&rf),$FA0000CD,"df-asl-cw-cf-B"}
  rf=-100000 ASL nb : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-b-B"}
  rf=-100000 ASL nw : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-w-B"}
  rf=-100000 ASL nl : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-l-B"}
  rf=-100000 ASL nq : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-q-B"}
  rf=-100000 ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-cb-B"}
  rf=-100000 ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-cw-B"}
  rf=-100000 ASL 3 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-cl-B"}
  rf=-100000 ASL 3.5 : !CheckEq{Peek.l(&rf),$C35000D4,"df-asl-cl-cf-B"}
  rf=-1.5 ASL nb : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-b-B"}
  rf=-1.5 ASL nw : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-w-B"}
  rf=-1.5 ASL nl : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-l-B"}
  rf=-1.5 ASL nq : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-q-B"}
  rf=-1.5 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-cb-B"}
  rf=-1.5 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-cw-B"}
  rf=-1.5 ASL 3 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-cl-B"}
  rf=-1.5 ASL 3.5 : !CheckEq{Peek.l(&rf),$C00000C4,"df-asl-cf-cf-B"}
  rf=vb ASR nb : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-b-B"}
  rf=vb ASR nw : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-w-B"}
  rf=vb ASR nl : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-l-B"}
  rf=vb ASR nq : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-q-B"}
  rf=vb ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-cb-B"}
  rf=vb ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-cw-B"}
  rf=vb ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-cl-B"}
  rf=vb ASR 3.5 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-b-cf-B"}
  rf=vw ASR nb : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-b-B"}
  rf=vw ASR nw : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-w-B"}
  rf=vw ASR nl : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-l-B"}
  rf=vw ASR nq : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-q-B"}
  rf=vw ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-cb-B"}
  rf=vw ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-cw-B"}
  rf=vw ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-cl-B"}
  rf=vw ASR 3.5 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-w-cf-B"}
  rf=vl ASR nb : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-b-B"}
  rf=vl ASR nw : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-w-B"}
  rf=vl ASR nl : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-l-B"}
  rf=vl ASR nq : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-q-B"}
  rf=vl ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-cb-B"}
  rf=vl ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-cw-B"}
  rf=vl ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-cl-B"}
  rf=vl ASR 3.5 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-l-cf-B"}
  rf=vq ASR nb : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-b-B"}
  rf=vq ASR nw : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-w-B"}
  rf=vq ASR nl : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-l-B"}
  rf=vq ASR nq : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-q-B"}
  rf=vq ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-cb-B"}
  rf=vq ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-cw-B"}
  rf=vq ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-cl-B"}
  rf=vq ASR 3.5 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-q-cf-B"}
  rf=-3 ASR nb : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-b-B"}
  rf=-3 ASR nw : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-w-B"}
  rf=-3 ASR nl : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-l-B"}
  rf=-3 ASR nq : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-q-B"}
  rf=-3 ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-cb-B"}
  rf=-3 ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-cw-B"}
  rf=-3 ASR 3 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-cl-B"}
  rf=-3 ASR 3.5 : !CheckEq{Peek.l(&rf),$800000C1,"df-asr-cb-cf-B"}
  rf=-1000 ASR nb : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-b-B"}
  rf=-1000 ASR nw : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-w-B"}
  rf=-1000 ASR nl : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-l-B"}
  rf=-1000 ASR nq : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-q-B"}
  rf=-1000 ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-cb-B"}
  rf=-1000 ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-cw-B"}
  rf=-1000 ASR 3 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-cl-B"}
  rf=-1000 ASR 3.5 : !CheckEq{Peek.l(&rf),$FA0000C7,"df-asr-cw-cf-B"}
  rf=-100000 ASR nb : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-b-B"}
  rf=-100000 ASR nw : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-w-B"}
  rf=-100000 ASR nl : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-l-B"}
  rf=-100000 ASR nq : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-q-B"}
  rf=-100000 ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-cb-B"}
  rf=-100000 ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-cw-B"}
  rf=-100000 ASR 3 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-cl-B"}
  rf=-100000 ASR 3.5 : !CheckEq{Peek.l(&rf),$C35000CE,"df-asr-cl-cf-B"}
  rf=-1.5 ASR nb : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-b-B"}
  rf=-1.5 ASR nw : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-w-B"}
  rf=-1.5 ASR nl : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-l-B"}
  rf=-1.5 ASR nq : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-q-B"}
  rf=-1.5 ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-cb-B"}
  rf=-1.5 ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-cw-B"}
  rf=-1.5 ASR 3 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-cl-B"}
  rf=-1.5 ASR 3.5 : !CheckEq{Peek.l(&rf),$C00000BE,"df-asr-cf-cf-B"}
!EndTestCase
