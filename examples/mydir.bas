; mydir - list a directory, sorted, with the sizes of the files
;
; Shows: calling AmigaDOS (Lock_, Examine_, ExNext_, UnLock_) with a
; FileInfoBlock in memory from AllocMem, reading its fields with Peek,
; the arguments of a program started from the Shell (NumPars, Par$),
; and a string array sorted with Sort.
; From the Shell: mydir [DIRECTORY]  (no argument: the current one)
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#maxentries=200
Dim names$(#maxentries)

dir$=""                              ; "" is the current directory
If NumPars>0 Then dir$=Par$(1)

; the FileInfoBlock: 260 bytes that AmigaDOS fills (AllocMem gives
; memory on a longword boundary, as AmigaDOS needs it)
fib.l=AllocMem(260,65536)            ; 65536: cleared memory
If fib=0 Then NPrint "Out of memory" : End

lock.l=Lock_(dir$,-2)                ; -2: shared lock, for reading
If lock=0
  NPrint "Can't find the directory '",dir$,"'"
  FreeMem fib,260
  End
EndIf

n=0 : files=0 : dirs=0 : bytes.l=0
If Examine_(lock,fib)                ; first the directory itself
  NPrint "Directory of ",Peek$(fib+8)
  While ExNext_(lock,fib)            ; then each entry in it
    name$=Peek$(fib+8)               ; +8: the name
    If Peek.l(fib+4)>0               ; +4: >0 a directory, <0 a file
      entry$="(dir)        "+name$
      dirs+1
    Else
      size.l=Peek.l(fib+124)         ; +124: the size in bytes
      entry$=RSet$(Str$(size),8)+"     "+name$
      files+1 : bytes+size
    EndIf
    ; a sort key of 32 characters in front: directories first, then
    ; by name
    If Peek.l(fib+4)>0 Then key$="1" Else key$="2"
    If n<#maxentries
      names$(n)=key$+LSet$(UCase$(name$),31)+entry$
      n+1
    EndIf
  Wend
EndIf
UnLock_ lock
FreeMem fib,260

; Sort sorts the whole array; the empty strings come first
Sort names$()
For i=0 To #maxentries
  If names$(i)<>""
    NPrint Mid$(names$(i),33)         ; without the sort key
  EndIf
Next

NPrint dirs," directories, ",files," files, ",bytes," bytes"
End
