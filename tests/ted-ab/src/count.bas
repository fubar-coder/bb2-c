; count - TED A/B source (56-run-again, 57-run-failed): every run writes the
; next of run1.txt, run2.txt, run3.txt
n$="TEDRUN:work/run1.txt"
If Exists(n$) Then n$="TEDRUN:work/run2.txt"
If Exists(n$) Then n$="TEDRUN:work/run3.txt"
If WriteFile(0,n$)
  FileOutput 0
  NPrint "ran"
  CloseFile 0
EndIf
End
