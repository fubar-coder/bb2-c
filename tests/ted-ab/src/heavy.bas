; heavy - TED A/B source (54-stop-compile): about 60000 statements through nested macros,
; a compile that takes a while (with the Object Buffer set large enough)
Macro a
a=a+1:a=a+1:a=a+1:a=a+1:a=a+1:a=a+1:a=a+1:a=a+1:a=a+1:a=a+1
End Macro
Macro b
!a:!a:!a:!a:!a:!a:!a:!a:!a:!a
End Macro
Macro c
!b:!b:!b:!b:!b:!b:!b:!b:!b:!b
End Macro
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
!c:!c:!c:!c:!c:!c:!c:!c:!c:!c
If WriteFile(0,"TEDRUN:work/heavy.txt")
  FileOutput 0
  NPrint "heavy ran"
  CloseFile 0
EndIf
End
