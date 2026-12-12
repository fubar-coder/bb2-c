; cut - writes blitz2:acidlibs without its last 4096 bytes to
; RAM:acidlibs.cut (libfile-truncated.test.toml copies it over the file)
If ReadFile(0,"blitz2:acidlibs")
  n.l=Lof(0)-4096
  m.l=AllocMem_(n,1)
  If m
    ReadMem 0,m,n
    If WriteFile(1,"RAM:acidlibs.cut")
      WriteMem 1,m,n
      CloseFile 1
    EndIf
    FreeMem_ m,n
  EndIf
  CloseFile 0
EndIf
End
