; frames-start-editor (#1439) - run from the editor, the program has the
; main program's frame like a program started from the CLI: it runs through
; Gosubs and a procedure and ends, the editor gets control back.
; Correct: the checks hold, the run ends.
DEFTYPE .l

Statement fe_proc{x}
  Shared y
  y=x+1
  Gosub fe_sub
  Statement Return
.fe_sub
  y=y*2
  Return
End Statement

!TestCase{editor_frames}
  fe_proc{4}
  !CheckEq{y,10,"y"}
  Gosub fe_top
  !CheckEq{z,7,"z"}
  Goto fe_end
.fe_top
  z=7
  Return
.fe_end
!EndTestCase
