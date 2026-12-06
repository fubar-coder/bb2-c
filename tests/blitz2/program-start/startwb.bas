; launcher tests (program-start.cmake): the program the editor runs
; (COMPILE & RUN) writes its stack size - tc_SPUpper - tc_SPLower of its
; task - and the name of its source into TEST:out/wb-project.prog
t.l=Peek.l(Peek.l(4)+276)
If WriteFile(0,"TEST:out/wb-project.prog")
  FileOutput 0
  NPrint "wb stack=",Peek.l(t+62)-Peek.l(t+58)
  CloseFile 0
EndIf
End
