; a call of each kind
Statement MyCleanup{n.l}
x.l=n
End Statement
Statement nothing{}
End Statement
Macro shut
CloseFile `1
End Macro
DEFTYPE .l
i=1
Defer CloseFile 0
Defer CloseFile i
Defer Free BitMap 0
Defer Free BitMap i+1
Defer MyCleanup{i}
Defer nothing{}
Defer !shut{0}
Defer CloseLibrary_ *base
Defer Peek.l(4)
Defer Chr$(65+i)
Defer NPrint "a",i
End
