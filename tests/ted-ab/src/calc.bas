; calc - TED A/B source (50-calc): writes out.txt when it runs
If WriteFile(0,"TEDRUN:work/out.txt")
  FileOutput 0
  NPrint "calc ok"
  CloseFile 0
EndIf
End
