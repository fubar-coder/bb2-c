; textview - load, show and save a text file
;
; Shows: the file requester (FileRequest$, with MaxLen for its strings),
; reading a text file line by line (ReadFile, FileInput, Edit$, Eof),
; writing one (WriteFile, FileOutput, NPrint), an array of strings, a
; window that shows a part of the text, scrolled with the cursor keys,
; and a menu.
; From the Shell: textview [FILE] opens FILE without the requester;
; textview FILE SECONDS TOFILE shows FILE for SECONDS, saves it as
; TOFILE and ends (the tests use this).
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

#maxlines=2000
#flags=$1+$2+$4+$8+$1000+$400          ; see the example windows
Dim lines$(#maxlines)
nlines=0 : top=0

; the strings of the file requester need room: MaxLen
MaxLen path$=160 : MaxLen fname$=64

; loads a file into lines$(), returns the number of lines or -1
Function loadtext{f$}
  Shared lines$()
  If ReadFile(0,f$)=0 Then Function Return -1
  FileInput 0
  n=0
  While Eof(0)=0 AND n<#maxlines
    lines$(n)=Edit$(250)
    n+1
  Wend
  CloseFile 0
  DefaultInput
  Function Return n
End Function

; saves the lines to a file, returns True if it worked
Function savetext{f$,n}
  Shared lines$()
  If WriteFile(1,f$)=0 Then Function Return False
  FileOutput 1
  For i=0 To n-1
    NPrint lines$(i)
  Next
  CloseFile 1
  Function Return True
End Function

; draws the lines from top on, as many as fit
Statement showtext{top,n}
  Shared lines$()
  cols.w=InnerWidth/8 : rows.w=InnerHeight/8   ; .w: whole numbers
  InnerCls 0
  For r=0 To rows-1
    If top+r<n
      WLocate 0,r*8 : Print Left$(lines$(top+r),cols)
    EndIf
  Next
End Statement

endafter=0 : name$="" : tofile$=""
If NumPars>0 Then name$=Par$(1)
If NumPars>2 Then endafter=Val(Par$(2)) : tofile$=Par$(3)

FindScreen 0
If name$=""
  name$=FileRequest$("Load a text file",path$,fname$)
  If name$="" Then End                  ; Cancel
EndIf
nlines=loadtext{name$}
If nlines<0 Then NPrint "Can't read ",name$ : End

; the longest item ends in spaces: the width of a menu is that of its longest
; text, and the shortcut (Amiga key and letter) is drawn over its right end
MenuTitle 0,0,"Project"
MenuItem 0,0,0,0,"Load...","O"
MenuItem 0,0,0,1,"Save as...     ","S"
MenuItem 0,0,0,2,"Quit","Q"

Window 0,20,20,440,160,#flags,name$,1,2
SetMenu 0
showtext{top,nlines}

done=False : ticks=0
Repeat
  ev.l=Event
  Select ev
    Case $400                           ; a key: scroll
      k=EventCode : rows.w=InnerHeight/8
      If k=$4C AND top>0 Then top-1 : showtext{top,nlines}        ; up
      If k=$4D AND top+rows<nlines Then top+1 : showtext{top,nlines} ; down
    Case $2                             ; a new size
      showtext{top,nlines}
    Case $100
      Select ItemHit
        Case 0
          f$=FileRequest$("Load a text file",path$,fname$)
          If f$<>""
            n=loadtext{f$}
            If n>=0 Then nlines=n : top=0 : name$=f$ : WTitle name$,""
            showtext{top,nlines}
          EndIf
        Case 1
          f$=FileRequest$("Save the text as",path$,fname$)
          If f$<>"" Then dummy=savetext{f$,nlines}
          WindowOutput 0
        Case 2
          done=True
      End Select
    Case $200
      done=True
    Case 0
      VWait : ticks+1
  End Select
  If endafter>0 AND ticks>=endafter*50 Then done=True
Until done

CloseWindow 0
DefaultOutput
NPrint name$,": ",nlines," lines"
If tofile$<>""
  If savetext{tofile$,nlines}
    DefaultOutput
    NPrint "Saved as ",tofile$
  EndIf
EndIf
End
