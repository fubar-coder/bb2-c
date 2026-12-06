; proc-name-fast - FAST is not a word of a procedure's definition (it is
; AB3 mode's, spec ab3-compat/procedures): a procedure may have the name
; FAST.
!TestBatchInit
  zo$=""
!EndTestBatchInit
Statement FAST{a.l}
  SHARED zo$
  zo$="fast "+Str$(a)
End Statement
!TestCase{proc_name_fast}
  FAST{3}
  !CheckStrEq{zo$,"fast 3","l1"}
!EndTestCase
