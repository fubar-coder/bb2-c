; cliarg - TED A/B source (51-cliarg): writes arg.txt with the CLI argument it got
If WriteFile(0,"TEDRUN:work/arg.txt")
  FileOutput 0
  NPrint NumPars," [",Par$(1),"] [",Par$(2),"]"
  CloseFile 0
EndIf
End
