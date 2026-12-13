; hello - the first program: output, input, variables and types
;
; Shows: Print and NPrint, reading a line with Edit$ and a number with
; Edit, variables of the types Byte (.b), Word (.w), Long (.l), Quick
; (.q, the default), Float (.f) and String ($), and a For loop.
; Runs in the Shell window (Amiga mode): type your answers there.
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

NPrint "Hello! This is Blitz Basic 2."
Print "What is your name? "
name$=StripTrail$(Edit$(40),32)       ; read a line, cut trailing spaces
If name$="" Then name$="stranger"
NPrint "Hello, ",name$,"!"

Print "How old are you? "
age.w=Edit(5)                         ; read a number
NPrint "In ten years you will be ",age+10,"."
NPrint ""

; every variable has a type; without a suffix it is a Quick
b.b=100                               ; Byte: -128 to 127
w.w=30000                             ; Word: -32768 to 32767
l.l=2000000000                        ; Long: about +-2 billion
q=3.25                                ; Quick: 16.16 fixed point
f.f=Sqr(2)                            ; Float: floating point
NPrint "A Byte:  ",b
NPrint "A Word:  ",w
NPrint "A Long:  ",l
NPrint "A Quick: ",q
NPrint "A Float: ",f

; a Byte wraps around when it gets too large
b+50
NPrint "100+50 in a Byte: ",b

; a loop with a string that grows
s$=""
For i=1 To 5
  s$=s$+"*"
  NPrint s$
Next
NPrint "Goodbye, ",name$,"."
End
