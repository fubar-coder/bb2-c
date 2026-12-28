; frames-end (#1439) - End in a subroutine of a nested procedure: the program
; ends with the main program's frame, so the finits run and its return
; address is found.
; Correct: return code 0, nothing behind End runs.
DEFTYPE .l

Statement end_deep{x}
  y=x
  Gosub ed_sub
  Pop Gosub
.ed_sub
  End
End Statement

Statement end_wrap{}
  end_deep{1}
End Statement

!TestCase{end_in_procedure}
  Goto ep_go
.ep_sub
  end_wrap{}
  !Check{0,"not_ended"}
  Return
.ep_go
  Gosub ep_sub
!EndTestCase
