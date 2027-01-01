; inline assembler in a procedure and not in the main program
.main
Defer CloseFile 0
Statement f{x.l}
.part
  Defer CloseFile x
  Statement Return
.sub
  RTS
End Statement
f{1}
End
