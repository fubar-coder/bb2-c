; errscope-places - the places of the Defers and handlers the compiler gives out
; (programs/blitz2/src/errscope.h, change defer-block-heads).  The rules are tested on the
; host (programs/blitz2/tests/host/test_errscope.cpp); this is what the compiler
; tells of its source: each kind of jump, label, Gosub, assembler, procedure, handler
; and SetInt routine.  The data sources are compiled only; errscope=places makes
; tedstub-c log the places each pass behind the first gets, and it fails every compile whose
; passes give out different ones.  An event is WHAT NUMBER,A,B,C:
;   d  a Defer: A its place, B the end of the places of its block, C 1: it takes
;      the first free one, 2 more: found by the stack pointer
;   h  a SetErr: A its place, B the place behind the Defers of its block, C 1: found by
;      the stack pointer
;   x  the end of a block: the places from A up to, without, B; C the place of its
;      handler + 1, 256 more: a handler can stand between them
;   r  a Return or Pop Gosub: A 1: it has a test
;   n  the procedure NUMBER: A its places
;   m  the main program: A its places, B its handlers
;   s  a Defer block of the store: the same
DEFTYPE .l

!TestCase{compiled}
  !CheckEq{0,0,"the data sources are compiled"}
!EndTestCase
