; closed - TED A/B source (58-closeed-nocli): the editor's screen is closed
; while it runs
CloseEd
If WriteFile(0,"TEDRUN:work/closed.txt")
  FileOutput 0
  NPrint "closed ran"
  CloseFile 0
EndIf
End
