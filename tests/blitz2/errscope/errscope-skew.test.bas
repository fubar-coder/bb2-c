; errscope-skew - the broken input of the comparison of the passes (errscope.h,
; change seterr-scope): errskew=1 makes tedstub-c's compiler count one Goto too
; many in every pass behind the first.  A program that is compiled again for its
; SetErr is refused then; the data of the first pass would not belong to it.
DEFTYPE .l

!TestCase{refused}
  !CheckEq{0,0,"the data sources are compiled"}
!EndTestCase
