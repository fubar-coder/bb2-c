; errscope - the blocks, SetErr, Defer and Goto the passes of the compiler meet
; (programs/blitz2/src/errscope.h, changes seterr-scope and scope-cleanup).  The data sources are
; compiled only; errscope=on makes tedstub-c log what each pass meets, and it
; fails every compile whose passes differ.  The configuration asserts the line of
; a pass behind the first.  An event is WHAT NUMBER,D,K,VALUE: D the open blocks,
; K the bytes they have on the stack, and
;   B  a block, VALUE its kind: 1 For, 2 While, 3 Repeat, 4 If, 5 Select
;   S  a SetErr, VALUE 1: it counts (a statement or a label is in it)
;   D  a Defer, VALUE 1: a Return there removes the Defers of its call
;   G  a Goto, P a Pop, b the end of a branch, e that of a block; VALUE the
;      depth from which handlers are removed, 0: none
;   l  a label, F the label of a Goto further up, VALUE the blocks still open
;   .  the end of the pass, NUMBER 2: a SetErr counts or a Defer is there, 1
;      more: and a call in the main program can run it, 4 more: a Defer is there
; CREATE EXECUTABLE has two passes, and three when NUMBER is not 0.
DEFTYPE .l

!TestCase{compiled}
  !CheckEq{0,0,"the data sources are compiled"}
!EndTestCase
