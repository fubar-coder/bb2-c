; compiler-expr-1235-df-a-now-01 (#1235) - expression matrix: named
; cells, context df, value set A, 456 cells
; An extension of the port (#1235): the operand-only type system: every
; operation is typed by its operands, the destination only converts the
; finished value; the original computes by the type so far.
; Correct: the source compiles and each cell has the value of the rework's rules
; (EM_RULES_TSR, tools/lib/exprmatrix/model.c); the original refuses a cell of
; it (Illegal Operator for Type), so nothing runs: the declared deviations.
; cells: df-not-b-A df-not-w-A df-not-l-A df-not-q-A df-not-cb-A
; cells: df-not-cw-A df-not-cl-A df-not-cf-A df-and-b-b-A df-and-b-w-A
; cells: df-and-b-l-A df-and-b-q-A df-and-b-cb-A df-and-b-cw-A
; cells: df-and-b-cl-A df-and-b-cf-A df-and-w-b-A df-and-w-w-A
; cells: df-and-w-l-A df-and-w-q-A df-and-w-cb-A df-and-w-cw-A
; cells: df-and-w-cl-A df-and-w-cf-A df-and-l-b-A df-and-l-w-A
; cells: df-and-l-l-A df-and-l-q-A df-and-l-cb-A df-and-l-cw-A
; cells: df-and-l-cl-A df-and-l-cf-A df-and-q-b-A df-and-q-w-A
; cells: df-and-q-l-A df-and-q-q-A df-and-q-cb-A df-and-q-cw-A
; cells: df-and-q-cl-A df-and-q-cf-A df-and-cb-b-A df-and-cb-w-A
; cells: df-and-cb-l-A df-and-cb-q-A df-and-cb-cb-A df-and-cb-cw-A
; cells: df-and-cb-cl-A df-and-cb-cf-A df-and-cw-b-A df-and-cw-w-A
; cells: df-and-cw-l-A df-and-cw-q-A df-and-cw-cb-A df-and-cw-cw-A
; cells: df-and-cw-cl-A df-and-cw-cf-A df-and-cl-b-A df-and-cl-w-A
; cells: df-and-cl-l-A df-and-cl-q-A df-and-cl-cb-A df-and-cl-cw-A
; cells: df-and-cl-cl-A df-and-cl-cf-A df-and-cf-b-A df-and-cf-w-A
; cells: df-and-cf-l-A df-and-cf-q-A df-and-cf-cb-A df-and-cf-cw-A
; cells: df-and-cf-cl-A df-and-cf-cf-A df-or-b-b-A df-or-b-w-A
; cells: df-or-b-l-A df-or-b-q-A df-or-b-cb-A df-or-b-cw-A df-or-b-cl-A
; cells: df-or-b-cf-A df-or-w-b-A df-or-w-w-A df-or-w-l-A df-or-w-q-A
; cells: df-or-w-cb-A df-or-w-cw-A df-or-w-cl-A df-or-w-cf-A df-or-l-b-A
; cells: df-or-l-w-A df-or-l-l-A df-or-l-q-A df-or-l-cb-A df-or-l-cw-A
; cells: df-or-l-cl-A df-or-l-cf-A df-or-q-b-A df-or-q-w-A df-or-q-l-A
; cells: df-or-q-q-A df-or-q-cb-A df-or-q-cw-A df-or-q-cl-A df-or-q-cf-A
; cells: df-or-cb-b-A df-or-cb-w-A df-or-cb-l-A df-or-cb-q-A
; cells: df-or-cb-cb-A df-or-cb-cw-A df-or-cb-cl-A df-or-cb-cf-A
; cells: df-or-cw-b-A df-or-cw-w-A df-or-cw-l-A df-or-cw-q-A
; cells: df-or-cw-cb-A df-or-cw-cw-A df-or-cw-cl-A df-or-cw-cf-A
; cells: df-or-cl-b-A df-or-cl-w-A df-or-cl-l-A df-or-cl-q-A
; cells: df-or-cl-cb-A df-or-cl-cw-A df-or-cl-cl-A df-or-cl-cf-A
; cells: df-or-cf-b-A df-or-cf-w-A df-or-cf-l-A df-or-cf-q-A
; cells: df-or-cf-cb-A df-or-cf-cw-A df-or-cf-cl-A df-or-cf-cf-A
; cells: df-eor-b-b-A df-eor-b-w-A df-eor-b-l-A df-eor-b-q-A
; cells: df-eor-b-cb-A df-eor-b-cw-A df-eor-b-cl-A df-eor-b-cf-A
; cells: df-eor-w-b-A df-eor-w-w-A df-eor-w-l-A df-eor-w-q-A
; cells: df-eor-w-cb-A df-eor-w-cw-A df-eor-w-cl-A df-eor-w-cf-A
; cells: df-eor-l-b-A df-eor-l-w-A df-eor-l-l-A df-eor-l-q-A
; cells: df-eor-l-cb-A df-eor-l-cw-A df-eor-l-cl-A df-eor-l-cf-A
; cells: df-eor-q-b-A df-eor-q-w-A df-eor-q-l-A df-eor-q-q-A
; cells: df-eor-q-cb-A df-eor-q-cw-A df-eor-q-cl-A df-eor-q-cf-A
; cells: df-eor-cb-b-A df-eor-cb-w-A df-eor-cb-l-A df-eor-cb-q-A
; cells: df-eor-cb-cb-A df-eor-cb-cw-A df-eor-cb-cl-A df-eor-cb-cf-A
; cells: df-eor-cw-b-A df-eor-cw-w-A df-eor-cw-l-A df-eor-cw-q-A
; cells: df-eor-cw-cb-A df-eor-cw-cw-A df-eor-cw-cl-A df-eor-cw-cf-A
; cells: df-eor-cl-b-A df-eor-cl-w-A df-eor-cl-l-A df-eor-cl-q-A
; cells: df-eor-cl-cb-A df-eor-cl-cw-A df-eor-cl-cl-A df-eor-cl-cf-A
; cells: df-eor-cf-b-A df-eor-cf-w-A df-eor-cf-l-A df-eor-cf-q-A
; cells: df-eor-cf-cb-A df-eor-cf-cw-A df-eor-cf-cl-A df-eor-cf-cf-A
; cells: df-lsl-b-b-A df-lsl-b-w-A df-lsl-b-l-A df-lsl-b-q-A
; cells: df-lsl-b-cb-A df-lsl-b-cw-A df-lsl-b-cl-A df-lsl-b-cf-A
; cells: df-lsl-w-b-A df-lsl-w-w-A df-lsl-w-l-A df-lsl-w-q-A
; cells: df-lsl-w-cb-A df-lsl-w-cw-A df-lsl-w-cl-A df-lsl-w-cf-A
; cells: df-lsl-l-b-A df-lsl-l-w-A df-lsl-l-l-A df-lsl-l-q-A
; cells: df-lsl-l-cb-A df-lsl-l-cw-A df-lsl-l-cl-A df-lsl-l-cf-A
; cells: df-lsl-q-b-A df-lsl-q-w-A df-lsl-q-l-A df-lsl-q-q-A
; cells: df-lsl-q-cb-A df-lsl-q-cw-A df-lsl-q-cl-A df-lsl-q-cf-A
; cells: df-lsl-cb-b-A df-lsl-cb-w-A df-lsl-cb-l-A df-lsl-cb-q-A
; cells: df-lsl-cb-cb-A df-lsl-cb-cw-A df-lsl-cb-cl-A df-lsl-cb-cf-A
; cells: df-lsl-cw-b-A df-lsl-cw-w-A df-lsl-cw-l-A df-lsl-cw-q-A
; cells: df-lsl-cw-cb-A df-lsl-cw-cw-A df-lsl-cw-cl-A df-lsl-cw-cf-A
; cells: df-lsl-cl-b-A df-lsl-cl-w-A df-lsl-cl-l-A df-lsl-cl-q-A
; cells: df-lsl-cl-cb-A df-lsl-cl-cw-A df-lsl-cl-cl-A df-lsl-cl-cf-A
; cells: df-lsl-cf-b-A df-lsl-cf-w-A df-lsl-cf-l-A df-lsl-cf-q-A
; cells: df-lsl-cf-cb-A df-lsl-cf-cw-A df-lsl-cf-cl-A df-lsl-cf-cf-A
; cells: df-lsr-b-b-A df-lsr-b-w-A df-lsr-b-l-A df-lsr-b-q-A
; cells: df-lsr-b-cb-A df-lsr-b-cw-A df-lsr-b-cl-A df-lsr-b-cf-A
; cells: df-lsr-w-b-A df-lsr-w-w-A df-lsr-w-l-A df-lsr-w-q-A
; cells: df-lsr-w-cb-A df-lsr-w-cw-A df-lsr-w-cl-A df-lsr-w-cf-A
; cells: df-lsr-l-b-A df-lsr-l-w-A df-lsr-l-l-A df-lsr-l-q-A
; cells: df-lsr-l-cb-A df-lsr-l-cw-A df-lsr-l-cl-A df-lsr-l-cf-A
; cells: df-lsr-q-b-A df-lsr-q-w-A df-lsr-q-l-A df-lsr-q-q-A
; cells: df-lsr-q-cb-A df-lsr-q-cw-A df-lsr-q-cl-A df-lsr-q-cf-A
; cells: df-lsr-cb-b-A df-lsr-cb-w-A df-lsr-cb-l-A df-lsr-cb-q-A
; cells: df-lsr-cb-cb-A df-lsr-cb-cw-A df-lsr-cb-cl-A df-lsr-cb-cf-A
; cells: df-lsr-cw-b-A df-lsr-cw-w-A df-lsr-cw-l-A df-lsr-cw-q-A
; cells: df-lsr-cw-cb-A df-lsr-cw-cw-A df-lsr-cw-cl-A df-lsr-cw-cf-A
; cells: df-lsr-cl-b-A df-lsr-cl-w-A df-lsr-cl-l-A df-lsr-cl-q-A
; cells: df-lsr-cl-cb-A df-lsr-cl-cw-A df-lsr-cl-cl-A df-lsr-cl-cf-A
; cells: df-lsr-cf-b-A df-lsr-cf-w-A df-lsr-cf-l-A df-lsr-cf-q-A
; cells: df-lsr-cf-cb-A df-lsr-cf-cw-A df-lsr-cf-cl-A df-lsr-cf-cf-A
; cells: df-asl-b-b-A df-asl-b-w-A df-asl-b-l-A df-asl-b-q-A
; cells: df-asl-b-cb-A df-asl-b-cw-A df-asl-b-cl-A df-asl-b-cf-A
; cells: df-asl-w-b-A df-asl-w-w-A df-asl-w-l-A df-asl-w-q-A
; cells: df-asl-w-cb-A df-asl-w-cw-A df-asl-w-cl-A df-asl-w-cf-A
; cells: df-asl-l-b-A df-asl-l-w-A df-asl-l-l-A df-asl-l-q-A
; cells: df-asl-l-cb-A df-asl-l-cw-A df-asl-l-cl-A df-asl-l-cf-A
; cells: df-asl-q-b-A df-asl-q-w-A df-asl-q-l-A df-asl-q-q-A
; cells: df-asl-q-cb-A df-asl-q-cw-A df-asl-q-cl-A df-asl-q-cf-A
; cells: df-asl-cb-b-A df-asl-cb-w-A df-asl-cb-l-A df-asl-cb-q-A
; cells: df-asl-cb-cb-A df-asl-cb-cw-A df-asl-cb-cl-A df-asl-cb-cf-A
; cells: df-asl-cw-b-A df-asl-cw-w-A df-asl-cw-l-A df-asl-cw-q-A
; cells: df-asl-cw-cb-A df-asl-cw-cw-A df-asl-cw-cl-A df-asl-cw-cf-A
; cells: df-asl-cl-b-A df-asl-cl-w-A df-asl-cl-l-A df-asl-cl-q-A
; cells: df-asl-cl-cb-A df-asl-cl-cw-A df-asl-cl-cl-A df-asl-cl-cf-A
; cells: df-asl-cf-b-A df-asl-cf-w-A df-asl-cf-l-A df-asl-cf-q-A
; cells: df-asl-cf-cb-A df-asl-cf-cw-A df-asl-cf-cl-A df-asl-cf-cf-A
; cells: df-asr-b-b-A df-asr-b-w-A df-asr-b-l-A df-asr-b-q-A
; cells: df-asr-b-cb-A df-asr-b-cw-A df-asr-b-cl-A df-asr-b-cf-A
; cells: df-asr-w-b-A df-asr-w-w-A df-asr-w-l-A df-asr-w-q-A
; cells: df-asr-w-cb-A df-asr-w-cw-A df-asr-w-cl-A df-asr-w-cf-A
; cells: df-asr-l-b-A df-asr-l-w-A df-asr-l-l-A df-asr-l-q-A
; cells: df-asr-l-cb-A df-asr-l-cw-A df-asr-l-cl-A df-asr-l-cf-A
; cells: df-asr-q-b-A df-asr-q-w-A df-asr-q-l-A df-asr-q-q-A
; cells: df-asr-q-cb-A df-asr-q-cw-A df-asr-q-cl-A df-asr-q-cf-A
; cells: df-asr-cb-b-A df-asr-cb-w-A df-asr-cb-l-A df-asr-cb-q-A
; cells: df-asr-cb-cb-A df-asr-cb-cw-A df-asr-cb-cl-A df-asr-cb-cf-A
; cells: df-asr-cw-b-A df-asr-cw-w-A df-asr-cw-l-A df-asr-cw-q-A
; cells: df-asr-cw-cb-A df-asr-cw-cw-A df-asr-cw-cl-A df-asr-cw-cf-A
; cells: df-asr-cl-b-A df-asr-cl-w-A df-asr-cl-l-A df-asr-cl-q-A
; cells: df-asr-cl-cb-A df-asr-cl-cw-A df-asr-cl-cl-A df-asr-cl-cf-A
; cells: df-asr-cf-b-A df-asr-cf-w-A df-asr-cf-l-A df-asr-cf-q-A
; cells: df-asr-cf-cb-A df-asr-cf-cw-A df-asr-cf-cl-A df-asr-cf-cf-A
; generated by exprmatrix expect from
; tests/corpus/tests-exprmatrix/matrix.txt (tools/exprmatrix/README.md);
; do not edit
!TestCase{cells}
  vb.b=3 : vw.w=1000 : vl.l=100000 : vq.q=1.5
  nb.b=2 : nw.w=2 : nl.l=2 : nq.q=2
  rf.f=0
  rf=NOT vb : !CheckEq{Peek.l(&rf),$800000C3,"df-not-b-A"}
  rf=NOT vw : !CheckEq{Peek.l(&rf),$FA4000CA,"df-not-w-A"}
  rf=NOT vl : !CheckEq{Peek.l(&rf),$C35080D1,"df-not-l-A"}
  rf=NOT vq : !CheckEq{Peek.l(&rf),$800000C2,"df-not-q-A"}
  rf=NOT 3 : !CheckEq{Peek.l(&rf),$800000C3,"df-not-cb-A"}
  rf=NOT 1000 : !CheckEq{Peek.l(&rf),$FA4000CA,"df-not-cw-A"}
  rf=NOT 100000 : !CheckEq{Peek.l(&rf),$C35080D1,"df-not-cl-A"}
  rf=NOT 1.5 : !CheckEq{Peek.l(&rf),$800000C2,"df-not-cf-A"}
  rf=vb AND vb : !CheckEq{Peek.l(&rf),$C0000042,"df-and-b-b-A"}
  rf=vb AND vw : !CheckEq{Peek.l(&rf),$00000000,"df-and-b-w-A"}
  rf=vb AND vl : !CheckEq{Peek.l(&rf),$00000000,"df-and-b-l-A"}
  rf=vb AND vq : !CheckEq{Peek.l(&rf),$80000041,"df-and-b-q-A"}
  rf=vb AND 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-and-b-cb-A"}
  rf=vb AND 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-b-cw-A"}
  rf=vb AND 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-b-cl-A"}
  rf=vb AND 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-and-b-cf-A"}
  rf=vw AND vb : !CheckEq{Peek.l(&rf),$00000000,"df-and-w-b-A"}
  rf=vw AND vw : !CheckEq{Peek.l(&rf),$FA00004A,"df-and-w-w-A"}
  rf=vw AND vl : !CheckEq{Peek.l(&rf),$A800004A,"df-and-w-l-A"}
  rf=vw AND vq : !CheckEq{Peek.l(&rf),$00000000,"df-and-w-q-A"}
  rf=vw AND 3 : !CheckEq{Peek.l(&rf),$00000000,"df-and-w-cb-A"}
  rf=vw AND 1000 : !CheckEq{Peek.l(&rf),$FA00004A,"df-and-w-cw-A"}
  rf=vw AND 100000 : !CheckEq{Peek.l(&rf),$A800004A,"df-and-w-cl-A"}
  rf=vw AND 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-and-w-cf-A"}
  rf=vl AND vb : !CheckEq{Peek.l(&rf),$00000000,"df-and-l-b-A"}
  rf=vl AND vw : !CheckEq{Peek.l(&rf),$A800004A,"df-and-l-w-A"}
  rf=vl AND vl : !CheckEq{Peek.l(&rf),$C3500051,"df-and-l-l-A"}
  rf=vl AND vq : !CheckEq{Peek.l(&rf),$00000000,"df-and-l-q-A"}
  rf=vl AND 3 : !CheckEq{Peek.l(&rf),$00000000,"df-and-l-cb-A"}
  rf=vl AND 1000 : !CheckEq{Peek.l(&rf),$A800004A,"df-and-l-cw-A"}
  rf=vl AND 100000 : !CheckEq{Peek.l(&rf),$C3500051,"df-and-l-cl-A"}
  rf=vl AND 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-and-l-cf-A"}
  rf=vq AND vb : !CheckEq{Peek.l(&rf),$80000041,"df-and-q-b-A"}
  rf=vq AND vw : !CheckEq{Peek.l(&rf),$00000000,"df-and-q-w-A"}
  rf=vq AND vl : !CheckEq{Peek.l(&rf),$00000000,"df-and-q-l-A"}
  rf=vq AND vq : !CheckEq{Peek.l(&rf),$80000041,"df-and-q-q-A"}
  rf=vq AND 3 : !CheckEq{Peek.l(&rf),$80000041,"df-and-q-cb-A"}
  rf=vq AND 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-q-cw-A"}
  rf=vq AND 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-q-cl-A"}
  rf=vq AND 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-and-q-cf-A"}
  rf=3 AND vb : !CheckEq{Peek.l(&rf),$C0000042,"df-and-cb-b-A"}
  rf=3 AND vw : !CheckEq{Peek.l(&rf),$00000000,"df-and-cb-w-A"}
  rf=3 AND vl : !CheckEq{Peek.l(&rf),$00000000,"df-and-cb-l-A"}
  rf=3 AND vq : !CheckEq{Peek.l(&rf),$80000041,"df-and-cb-q-A"}
  rf=3 AND 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-and-cb-cb-A"}
  rf=3 AND 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cb-cw-A"}
  rf=3 AND 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cb-cl-A"}
  rf=3 AND 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-and-cb-cf-A"}
  rf=1000 AND vb : !CheckEq{Peek.l(&rf),$00000000,"df-and-cw-b-A"}
  rf=1000 AND vw : !CheckEq{Peek.l(&rf),$FA00004A,"df-and-cw-w-A"}
  rf=1000 AND vl : !CheckEq{Peek.l(&rf),$A800004A,"df-and-cw-l-A"}
  rf=1000 AND vq : !CheckEq{Peek.l(&rf),$00000000,"df-and-cw-q-A"}
  rf=1000 AND 3 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cw-cb-A"}
  rf=1000 AND 1000 : !CheckEq{Peek.l(&rf),$FA00004A,"df-and-cw-cw-A"}
  rf=1000 AND 100000 : !CheckEq{Peek.l(&rf),$A800004A,"df-and-cw-cl-A"}
  rf=1000 AND 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cw-cf-A"}
  rf=100000 AND vb : !CheckEq{Peek.l(&rf),$00000000,"df-and-cl-b-A"}
  rf=100000 AND vw : !CheckEq{Peek.l(&rf),$A800004A,"df-and-cl-w-A"}
  rf=100000 AND vl : !CheckEq{Peek.l(&rf),$C3500051,"df-and-cl-l-A"}
  rf=100000 AND vq : !CheckEq{Peek.l(&rf),$00000000,"df-and-cl-q-A"}
  rf=100000 AND 3 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cl-cb-A"}
  rf=100000 AND 1000 : !CheckEq{Peek.l(&rf),$A800004A,"df-and-cl-cw-A"}
  rf=100000 AND 100000 : !CheckEq{Peek.l(&rf),$C3500051,"df-and-cl-cl-A"}
  rf=100000 AND 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cl-cf-A"}
  rf=1.5 AND vb : !CheckEq{Peek.l(&rf),$80000041,"df-and-cf-b-A"}
  rf=1.5 AND vw : !CheckEq{Peek.l(&rf),$00000000,"df-and-cf-w-A"}
  rf=1.5 AND vl : !CheckEq{Peek.l(&rf),$00000000,"df-and-cf-l-A"}
  rf=1.5 AND vq : !CheckEq{Peek.l(&rf),$80000041,"df-and-cf-q-A"}
  rf=1.5 AND 3 : !CheckEq{Peek.l(&rf),$80000041,"df-and-cf-cb-A"}
  rf=1.5 AND 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cf-cw-A"}
  rf=1.5 AND 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-and-cf-cl-A"}
  rf=1.5 AND 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-and-cf-cf-A"}
  rf=vb OR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-or-b-b-A"}
  rf=vb OR vw : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-b-w-A"}
  rf=vb OR vl : !CheckEq{Peek.l(&rf),$C3518051,"df-or-b-l-A"}
  rf=vb OR vq : !CheckEq{Peek.l(&rf),$C0000042,"df-or-b-q-A"}
  rf=vb OR 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-b-cb-A"}
  rf=vb OR 1000 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-b-cw-A"}
  rf=vb OR 100000 : !CheckEq{Peek.l(&rf),$C3518051,"df-or-b-cl-A"}
  rf=vb OR 1.5 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-b-cf-A"}
  rf=vw OR vb : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-w-b-A"}
  rf=vw OR vw : !CheckEq{Peek.l(&rf),$FA00004A,"df-or-w-w-A"}
  rf=vw OR vl : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-w-l-A"}
  rf=vw OR vq : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-w-q-A"}
  rf=vw OR 3 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-w-cb-A"}
  rf=vw OR 1000 : !CheckEq{Peek.l(&rf),$FA00004A,"df-or-w-cw-A"}
  rf=vw OR 100000 : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-w-cl-A"}
  rf=vw OR 1.5 : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-w-cf-A"}
  rf=vl OR vb : !CheckEq{Peek.l(&rf),$C3518051,"df-or-l-b-A"}
  rf=vl OR vw : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-l-w-A"}
  rf=vl OR vl : !CheckEq{Peek.l(&rf),$C3500051,"df-or-l-l-A"}
  rf=vl OR vq : !CheckEq{Peek.l(&rf),$C3508051,"df-or-l-q-A"}
  rf=vl OR 3 : !CheckEq{Peek.l(&rf),$C3518051,"df-or-l-cb-A"}
  rf=vl OR 1000 : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-l-cw-A"}
  rf=vl OR 100000 : !CheckEq{Peek.l(&rf),$C3500051,"df-or-l-cl-A"}
  rf=vl OR 1.5 : !CheckEq{Peek.l(&rf),$C3508051,"df-or-l-cf-A"}
  rf=vq OR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-or-q-b-A"}
  rf=vq OR vw : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-q-w-A"}
  rf=vq OR vl : !CheckEq{Peek.l(&rf),$C3508051,"df-or-q-l-A"}
  rf=vq OR vq : !CheckEq{Peek.l(&rf),$80000041,"df-or-q-q-A"}
  rf=vq OR 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-q-cb-A"}
  rf=vq OR 1000 : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-q-cw-A"}
  rf=vq OR 100000 : !CheckEq{Peek.l(&rf),$C3508051,"df-or-q-cl-A"}
  rf=vq OR 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-or-q-cf-A"}
  rf=3 OR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cb-b-A"}
  rf=3 OR vw : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-cb-w-A"}
  rf=3 OR vl : !CheckEq{Peek.l(&rf),$C3518051,"df-or-cb-l-A"}
  rf=3 OR vq : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cb-q-A"}
  rf=3 OR 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cb-cb-A"}
  rf=3 OR 1000 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-cb-cw-A"}
  rf=3 OR 100000 : !CheckEq{Peek.l(&rf),$C3518051,"df-or-cb-cl-A"}
  rf=3 OR 1.5 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cb-cf-A"}
  rf=1000 OR vb : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-cw-b-A"}
  rf=1000 OR vw : !CheckEq{Peek.l(&rf),$FA00004A,"df-or-cw-w-A"}
  rf=1000 OR vl : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-cw-l-A"}
  rf=1000 OR vq : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-cw-q-A"}
  rf=1000 OR 3 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-or-cw-cb-A"}
  rf=1000 OR 1000 : !CheckEq{Peek.l(&rf),$FA00004A,"df-or-cw-cw-A"}
  rf=1000 OR 100000 : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-cw-cl-A"}
  rf=1000 OR 1.5 : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-cw-cf-A"}
  rf=100000 OR vb : !CheckEq{Peek.l(&rf),$C3518051,"df-or-cl-b-A"}
  rf=100000 OR vw : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-cl-w-A"}
  rf=100000 OR vl : !CheckEq{Peek.l(&rf),$C3500051,"df-or-cl-l-A"}
  rf=100000 OR vq : !CheckEq{Peek.l(&rf),$C3508051,"df-or-cl-q-A"}
  rf=100000 OR 3 : !CheckEq{Peek.l(&rf),$C3518051,"df-or-cl-cb-A"}
  rf=100000 OR 1000 : !CheckEq{Peek.l(&rf),$C3F40051,"df-or-cl-cw-A"}
  rf=100000 OR 100000 : !CheckEq{Peek.l(&rf),$C3500051,"df-or-cl-cl-A"}
  rf=100000 OR 1.5 : !CheckEq{Peek.l(&rf),$C3508051,"df-or-cl-cf-A"}
  rf=1.5 OR vb : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cf-b-A"}
  rf=1.5 OR vw : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-cf-w-A"}
  rf=1.5 OR vl : !CheckEq{Peek.l(&rf),$C3508051,"df-or-cf-l-A"}
  rf=1.5 OR vq : !CheckEq{Peek.l(&rf),$80000041,"df-or-cf-q-A"}
  rf=1.5 OR 3 : !CheckEq{Peek.l(&rf),$C0000042,"df-or-cf-cb-A"}
  rf=1.5 OR 1000 : !CheckEq{Peek.l(&rf),$FA40004A,"df-or-cf-cw-A"}
  rf=1.5 OR 100000 : !CheckEq{Peek.l(&rf),$C3508051,"df-or-cf-cl-A"}
  rf=1.5 OR 1.5 : !CheckEq{Peek.l(&rf),$80000041,"df-or-cf-cf-A"}
  rf=vb EOR vb : !CheckEq{Peek.l(&rf),$00000000,"df-eor-b-b-A"}
  rf=vb EOR vw : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-b-w-A"}
  rf=vb EOR vl : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-b-l-A"}
  rf=vb EOR vq : !CheckEq{Peek.l(&rf),$80000042,"df-eor-b-q-A"}
  rf=vb EOR 3 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-b-cb-A"}
  rf=vb EOR 1000 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-b-cw-A"}
  rf=vb EOR 100000 : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-b-cl-A"}
  rf=vb EOR 1.5 : !CheckEq{Peek.l(&rf),$80000042,"df-eor-b-cf-A"}
  rf=vw EOR vb : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-w-b-A"}
  rf=vw EOR vw : !CheckEq{Peek.l(&rf),$00000000,"df-eor-w-w-A"}
  rf=vw EOR vl : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-w-l-A"}
  rf=vw EOR vq : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-w-q-A"}
  rf=vw EOR 3 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-w-cb-A"}
  rf=vw EOR 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-w-cw-A"}
  rf=vw EOR 100000 : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-w-cl-A"}
  rf=vw EOR 1.5 : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-w-cf-A"}
  rf=vl EOR vb : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-l-b-A"}
  rf=vl EOR vw : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-l-w-A"}
  rf=vl EOR vl : !CheckEq{Peek.l(&rf),$00000000,"df-eor-l-l-A"}
  rf=vl EOR vq : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-l-q-A"}
  rf=vl EOR 3 : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-l-cb-A"}
  rf=vl EOR 1000 : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-l-cw-A"}
  rf=vl EOR 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-l-cl-A"}
  rf=vl EOR 1.5 : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-l-cf-A"}
  rf=vq EOR vb : !CheckEq{Peek.l(&rf),$80000042,"df-eor-q-b-A"}
  rf=vq EOR vw : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-q-w-A"}
  rf=vq EOR vl : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-q-l-A"}
  rf=vq EOR vq : !CheckEq{Peek.l(&rf),$00000000,"df-eor-q-q-A"}
  rf=vq EOR 3 : !CheckEq{Peek.l(&rf),$80000042,"df-eor-q-cb-A"}
  rf=vq EOR 1000 : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-q-cw-A"}
  rf=vq EOR 100000 : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-q-cl-A"}
  rf=vq EOR 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-q-cf-A"}
  rf=3 EOR vb : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cb-b-A"}
  rf=3 EOR vw : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-cb-w-A"}
  rf=3 EOR vl : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-cb-l-A"}
  rf=3 EOR vq : !CheckEq{Peek.l(&rf),$80000042,"df-eor-cb-q-A"}
  rf=3 EOR 3 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cb-cb-A"}
  rf=3 EOR 1000 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-cb-cw-A"}
  rf=3 EOR 100000 : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-cb-cl-A"}
  rf=3 EOR 1.5 : !CheckEq{Peek.l(&rf),$80000042,"df-eor-cb-cf-A"}
  rf=1000 EOR vb : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-cw-b-A"}
  rf=1000 EOR vw : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cw-w-A"}
  rf=1000 EOR vl : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-cw-l-A"}
  rf=1000 EOR vq : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-cw-q-A"}
  rf=1000 EOR 3 : !CheckEq{Peek.l(&rf),$FAC0004A,"df-eor-cw-cb-A"}
  rf=1000 EOR 1000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cw-cw-A"}
  rf=1000 EOR 100000 : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-cw-cl-A"}
  rf=1000 EOR 1.5 : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-cw-cf-A"}
  rf=100000 EOR vb : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-cl-b-A"}
  rf=100000 EOR vw : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-cl-w-A"}
  rf=100000 EOR vl : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cl-l-A"}
  rf=100000 EOR vq : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-cl-q-A"}
  rf=100000 EOR 3 : !CheckEq{Peek.l(&rf),$C3518051,"df-eor-cl-cb-A"}
  rf=100000 EOR 1000 : !CheckEq{Peek.l(&rf),$C2A40051,"df-eor-cl-cw-A"}
  rf=100000 EOR 100000 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cl-cl-A"}
  rf=100000 EOR 1.5 : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-cl-cf-A"}
  rf=1.5 EOR vb : !CheckEq{Peek.l(&rf),$80000042,"df-eor-cf-b-A"}
  rf=1.5 EOR vw : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-cf-w-A"}
  rf=1.5 EOR vl : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-cf-l-A"}
  rf=1.5 EOR vq : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cf-q-A"}
  rf=1.5 EOR 3 : !CheckEq{Peek.l(&rf),$80000042,"df-eor-cf-cb-A"}
  rf=1.5 EOR 1000 : !CheckEq{Peek.l(&rf),$FA40004A,"df-eor-cf-cw-A"}
  rf=1.5 EOR 100000 : !CheckEq{Peek.l(&rf),$C3508051,"df-eor-cf-cl-A"}
  rf=1.5 EOR 1.5 : !CheckEq{Peek.l(&rf),$00000000,"df-eor-cf-cf-A"}
  rf=vb LSL nb : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-b-A"}
  rf=vb LSL nw : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-w-A"}
  rf=vb LSL nl : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-l-A"}
  rf=vb LSL nq : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-q-A"}
  rf=vb LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-cb-A"}
  rf=vb LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-cw-A"}
  rf=vb LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-cl-A"}
  rf=vb LSL 2.5 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-b-cf-A"}
  rf=vw LSL nb : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-b-A"}
  rf=vw LSL nw : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-w-A"}
  rf=vw LSL nl : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-l-A"}
  rf=vw LSL nq : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-q-A"}
  rf=vw LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-cb-A"}
  rf=vw LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-cw-A"}
  rf=vw LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-cl-A"}
  rf=vw LSL 2.5 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-w-cf-A"}
  rf=vl LSL nb : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-b-A"}
  rf=vl LSL nw : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-w-A"}
  rf=vl LSL nl : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-l-A"}
  rf=vl LSL nq : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-q-A"}
  rf=vl LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-cb-A"}
  rf=vl LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-cw-A"}
  rf=vl LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-cl-A"}
  rf=vl LSL 2.5 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-l-cf-A"}
  rf=vq LSL nb : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-b-A"}
  rf=vq LSL nw : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-w-A"}
  rf=vq LSL nl : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-l-A"}
  rf=vq LSL nq : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-q-A"}
  rf=vq LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-cb-A"}
  rf=vq LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-cw-A"}
  rf=vq LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-cl-A"}
  rf=vq LSL 2.5 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-q-cf-A"}
  rf=3 LSL nb : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-b-A"}
  rf=3 LSL nw : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-w-A"}
  rf=3 LSL nl : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-l-A"}
  rf=3 LSL nq : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-q-A"}
  rf=3 LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-cb-A"}
  rf=3 LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-cw-A"}
  rf=3 LSL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-cl-A"}
  rf=3 LSL 2.5 : !CheckEq{Peek.l(&rf),$C0000044,"df-lsl-cb-cf-A"}
  rf=1000 LSL nb : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-b-A"}
  rf=1000 LSL nw : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-w-A"}
  rf=1000 LSL nl : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-l-A"}
  rf=1000 LSL nq : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-q-A"}
  rf=1000 LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-cb-A"}
  rf=1000 LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-cw-A"}
  rf=1000 LSL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-cl-A"}
  rf=1000 LSL 2.5 : !CheckEq{Peek.l(&rf),$FA00004C,"df-lsl-cw-cf-A"}
  rf=100000 LSL nb : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-b-A"}
  rf=100000 LSL nw : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-w-A"}
  rf=100000 LSL nl : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-l-A"}
  rf=100000 LSL nq : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-q-A"}
  rf=100000 LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-cb-A"}
  rf=100000 LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-cw-A"}
  rf=100000 LSL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-cl-A"}
  rf=100000 LSL 2.5 : !CheckEq{Peek.l(&rf),$C3500053,"df-lsl-cl-cf-A"}
  rf=1.5 LSL nb : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-b-A"}
  rf=1.5 LSL nw : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-w-A"}
  rf=1.5 LSL nl : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-l-A"}
  rf=1.5 LSL nq : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-q-A"}
  rf=1.5 LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-cb-A"}
  rf=1.5 LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-cw-A"}
  rf=1.5 LSL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-cl-A"}
  rf=1.5 LSL 2.5 : !CheckEq{Peek.l(&rf),$C0000043,"df-lsl-cf-cf-A"}
  rf=vb LSR nb : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-b-A"}
  rf=vb LSR nw : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-w-A"}
  rf=vb LSR nl : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-l-A"}
  rf=vb LSR nq : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-q-A"}
  rf=vb LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-cb-A"}
  rf=vb LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-cw-A"}
  rf=vb LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-cl-A"}
  rf=vb LSR 2.5 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-b-cf-A"}
  rf=vw LSR nb : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-b-A"}
  rf=vw LSR nw : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-w-A"}
  rf=vw LSR nl : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-l-A"}
  rf=vw LSR nq : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-q-A"}
  rf=vw LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-cb-A"}
  rf=vw LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-cw-A"}
  rf=vw LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-cl-A"}
  rf=vw LSR 2.5 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-w-cf-A"}
  rf=vl LSR nb : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-b-A"}
  rf=vl LSR nw : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-w-A"}
  rf=vl LSR nl : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-l-A"}
  rf=vl LSR nq : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-q-A"}
  rf=vl LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-cb-A"}
  rf=vl LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-cw-A"}
  rf=vl LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-cl-A"}
  rf=vl LSR 2.5 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-l-cf-A"}
  rf=vq LSR nb : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-b-A"}
  rf=vq LSR nw : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-w-A"}
  rf=vq LSR nl : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-l-A"}
  rf=vq LSR nq : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-q-A"}
  rf=vq LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-cb-A"}
  rf=vq LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-cw-A"}
  rf=vq LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-cl-A"}
  rf=vq LSR 2.5 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-q-cf-A"}
  rf=3 LSR nb : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-b-A"}
  rf=3 LSR nw : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-w-A"}
  rf=3 LSR nl : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-l-A"}
  rf=3 LSR nq : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-q-A"}
  rf=3 LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-cb-A"}
  rf=3 LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-cw-A"}
  rf=3 LSR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-cl-A"}
  rf=3 LSR 2.5 : !CheckEq{Peek.l(&rf),$00000000,"df-lsr-cb-cf-A"}
  rf=1000 LSR nb : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-b-A"}
  rf=1000 LSR nw : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-w-A"}
  rf=1000 LSR nl : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-l-A"}
  rf=1000 LSR nq : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-q-A"}
  rf=1000 LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-cb-A"}
  rf=1000 LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-cw-A"}
  rf=1000 LSR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-cl-A"}
  rf=1000 LSR 2.5 : !CheckEq{Peek.l(&rf),$FA000048,"df-lsr-cw-cf-A"}
  rf=100000 LSR nb : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-b-A"}
  rf=100000 LSR nw : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-w-A"}
  rf=100000 LSR nl : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-l-A"}
  rf=100000 LSR nq : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-q-A"}
  rf=100000 LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-cb-A"}
  rf=100000 LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-cw-A"}
  rf=100000 LSR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-cl-A"}
  rf=100000 LSR 2.5 : !CheckEq{Peek.l(&rf),$C350004F,"df-lsr-cl-cf-A"}
  rf=1.5 LSR nb : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-b-A"}
  rf=1.5 LSR nw : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-w-A"}
  rf=1.5 LSR nl : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-l-A"}
  rf=1.5 LSR nq : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-q-A"}
  rf=1.5 LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-cb-A"}
  rf=1.5 LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-cw-A"}
  rf=1.5 LSR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-cl-A"}
  rf=1.5 LSR 2.5 : !CheckEq{Peek.l(&rf),$C000003F,"df-lsr-cf-cf-A"}
  rf=vb ASL nb : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-b-A"}
  rf=vb ASL nw : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-w-A"}
  rf=vb ASL nl : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-l-A"}
  rf=vb ASL nq : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-q-A"}
  rf=vb ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-cb-A"}
  rf=vb ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-cw-A"}
  rf=vb ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-cl-A"}
  rf=vb ASL 2.5 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-b-cf-A"}
  rf=vw ASL nb : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-b-A"}
  rf=vw ASL nw : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-w-A"}
  rf=vw ASL nl : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-l-A"}
  rf=vw ASL nq : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-q-A"}
  rf=vw ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-cb-A"}
  rf=vw ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-cw-A"}
  rf=vw ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-cl-A"}
  rf=vw ASL 2.5 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-w-cf-A"}
  rf=vl ASL nb : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-b-A"}
  rf=vl ASL nw : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-w-A"}
  rf=vl ASL nl : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-l-A"}
  rf=vl ASL nq : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-q-A"}
  rf=vl ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-cb-A"}
  rf=vl ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-cw-A"}
  rf=vl ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-cl-A"}
  rf=vl ASL 2.5 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-l-cf-A"}
  rf=vq ASL nb : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-b-A"}
  rf=vq ASL nw : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-w-A"}
  rf=vq ASL nl : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-l-A"}
  rf=vq ASL nq : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-q-A"}
  rf=vq ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-cb-A"}
  rf=vq ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-cw-A"}
  rf=vq ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-cl-A"}
  rf=vq ASL 2.5 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-q-cf-A"}
  rf=3 ASL nb : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-b-A"}
  rf=3 ASL nw : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-w-A"}
  rf=3 ASL nl : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-l-A"}
  rf=3 ASL nq : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-q-A"}
  rf=3 ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-cb-A"}
  rf=3 ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-cw-A"}
  rf=3 ASL 2 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-cl-A"}
  rf=3 ASL 2.5 : !CheckEq{Peek.l(&rf),$C0000044,"df-asl-cb-cf-A"}
  rf=1000 ASL nb : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-b-A"}
  rf=1000 ASL nw : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-w-A"}
  rf=1000 ASL nl : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-l-A"}
  rf=1000 ASL nq : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-q-A"}
  rf=1000 ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-cb-A"}
  rf=1000 ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-cw-A"}
  rf=1000 ASL 2 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-cl-A"}
  rf=1000 ASL 2.5 : !CheckEq{Peek.l(&rf),$FA00004C,"df-asl-cw-cf-A"}
  rf=100000 ASL nb : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-b-A"}
  rf=100000 ASL nw : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-w-A"}
  rf=100000 ASL nl : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-l-A"}
  rf=100000 ASL nq : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-q-A"}
  rf=100000 ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-cb-A"}
  rf=100000 ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-cw-A"}
  rf=100000 ASL 2 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-cl-A"}
  rf=100000 ASL 2.5 : !CheckEq{Peek.l(&rf),$C3500053,"df-asl-cl-cf-A"}
  rf=1.5 ASL nb : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-b-A"}
  rf=1.5 ASL nw : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-w-A"}
  rf=1.5 ASL nl : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-l-A"}
  rf=1.5 ASL nq : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-q-A"}
  rf=1.5 ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-cb-A"}
  rf=1.5 ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-cw-A"}
  rf=1.5 ASL 2 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-cl-A"}
  rf=1.5 ASL 2.5 : !CheckEq{Peek.l(&rf),$C0000043,"df-asl-cf-cf-A"}
  rf=vb ASR nb : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-b-A"}
  rf=vb ASR nw : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-w-A"}
  rf=vb ASR nl : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-l-A"}
  rf=vb ASR nq : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-q-A"}
  rf=vb ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-cb-A"}
  rf=vb ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-cw-A"}
  rf=vb ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-cl-A"}
  rf=vb ASR 2.5 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-b-cf-A"}
  rf=vw ASR nb : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-b-A"}
  rf=vw ASR nw : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-w-A"}
  rf=vw ASR nl : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-l-A"}
  rf=vw ASR nq : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-q-A"}
  rf=vw ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-cb-A"}
  rf=vw ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-cw-A"}
  rf=vw ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-cl-A"}
  rf=vw ASR 2.5 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-w-cf-A"}
  rf=vl ASR nb : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-b-A"}
  rf=vl ASR nw : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-w-A"}
  rf=vl ASR nl : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-l-A"}
  rf=vl ASR nq : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-q-A"}
  rf=vl ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-cb-A"}
  rf=vl ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-cw-A"}
  rf=vl ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-cl-A"}
  rf=vl ASR 2.5 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-l-cf-A"}
  rf=vq ASR nb : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-b-A"}
  rf=vq ASR nw : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-w-A"}
  rf=vq ASR nl : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-l-A"}
  rf=vq ASR nq : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-q-A"}
  rf=vq ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-cb-A"}
  rf=vq ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-cw-A"}
  rf=vq ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-cl-A"}
  rf=vq ASR 2.5 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-q-cf-A"}
  rf=3 ASR nb : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-b-A"}
  rf=3 ASR nw : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-w-A"}
  rf=3 ASR nl : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-l-A"}
  rf=3 ASR nq : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-q-A"}
  rf=3 ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-cb-A"}
  rf=3 ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-cw-A"}
  rf=3 ASR 2 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-cl-A"}
  rf=3 ASR 2.5 : !CheckEq{Peek.l(&rf),$00000000,"df-asr-cb-cf-A"}
  rf=1000 ASR nb : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-b-A"}
  rf=1000 ASR nw : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-w-A"}
  rf=1000 ASR nl : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-l-A"}
  rf=1000 ASR nq : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-q-A"}
  rf=1000 ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-cb-A"}
  rf=1000 ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-cw-A"}
  rf=1000 ASR 2 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-cl-A"}
  rf=1000 ASR 2.5 : !CheckEq{Peek.l(&rf),$FA000048,"df-asr-cw-cf-A"}
  rf=100000 ASR nb : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-b-A"}
  rf=100000 ASR nw : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-w-A"}
  rf=100000 ASR nl : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-l-A"}
  rf=100000 ASR nq : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-q-A"}
  rf=100000 ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-cb-A"}
  rf=100000 ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-cw-A"}
  rf=100000 ASR 2 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-cl-A"}
  rf=100000 ASR 2.5 : !CheckEq{Peek.l(&rf),$C350004F,"df-asr-cl-cf-A"}
  rf=1.5 ASR nb : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-b-A"}
  rf=1.5 ASR nw : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-w-A"}
  rf=1.5 ASR nl : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-l-A"}
  rf=1.5 ASR nq : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-q-A"}
  rf=1.5 ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-cb-A"}
  rf=1.5 ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-cw-A"}
  rf=1.5 ASR 2 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-cl-A"}
  rf=1.5 ASR 2.5 : !CheckEq{Peek.l(&rf),$C000003F,"df-asr-cf-cf-A"}
!EndTestCase
