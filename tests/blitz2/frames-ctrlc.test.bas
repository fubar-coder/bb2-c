; frames-ctrlc (#1440) - the end after Ctrl-C at a console output finds the
; program's return address above the main program's frame, whose saved A4 of
; 0 marks it, while the list of Gosubs is not empty (the driver's Gosub).
; The code of the original compiler has no frame: with the port's libraries
; the address is found there too.
; Correct: "***Break", return code 20, on every Kickstart (what the Shell
; leaves behind the return address differs).
DEFTYPE .l

!TestCase{ctrl_c}
  SetSignal_ $1000,$1000
  NPrint "signalled"
  !Check{0,"not_stopped"}
  SetSignal_ 0,$1000
!EndTestCase
