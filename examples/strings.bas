; strings - working with strings
;
; Shows: Len, Left$, Right$, Mid$, Instr, UCase$, LCase$, Replace$,
; String$, LSet$, RSet$, Centre$, Str$, Val, Chr$, Asc, Hex$ and Bin$,
; and a small Function that reverses a string.
; Runs in the Shell window (Amiga mode).
;
; This example may be used, copied and changed without restriction.

; Without WBStartup a program started from a Workbench icon crashes.
WBStartup

Function$ reverse{s$}
  r$=""
  For i=Len(s$) To 1 Step -1
    r$=r$+Mid$(s$,i,1)
  Next
  Function Return r$
End Function

s$="Blitz Basic on the Amiga"
NPrint "The text:    ",s$
NPrint "Its length:  ",Len(s$)
NPrint "Left 5:      ",Left$(s$,5)
NPrint "Right 5:     ",Right$(s$,5)
NPrint "Mid 7,5:     ",Mid$(s$,7,5)
NPrint "Upper case:  ",UCase$(s$)
NPrint "Lower case:  ",LCase$(s$)
NPrint "Reversed:    ",reverse{s$}

; Instr gives the position of one string in another, 0 if it is not there
NPrint "'Basic' at:  ",Instr(s$,"Basic")
NPrint "'C' at:      ",Instr(s$,"C")

; count the words: every space starts a new one
words=1 : p=Instr(s$," ")
While p>0
  words+1
  p=Instr(s$," ",p+1)
Wend
NPrint "Words:       ",words

NPrint "Replaced:    ",Replace$(s$,"Amiga","A500")
NPrint ""

; fixed width columns
NPrint "[",LSet$("left",10),"]"
NPrint "[",RSet$("right",10),"]"
NPrint "[",Centre$("centre",10),"]"
NPrint String$("-=",12)
NPrint ""

; numbers and strings
n$=Str$(1234)
NPrint "Str$(1234) has ",Len(n$)," characters: '",n$,"'"
NPrint "Val(",Chr$(34),"42.5",Chr$(34),")*2 = ",Val("42.5")*2
NPrint "Asc(",Chr$(34),"A",Chr$(34),") = ",Asc("A"),", Chr$(66) = ",Chr$(66)
; Hex$ and Bin$ give all 8 and 32 digits of a Long
NPrint "255 in hex: ",Right$(Hex$(255),2),", 10 in binary: ",Right$(Bin$(10),8)

; build a string character by character
a$=""
For c=Asc("a") To Asc("z")
  a$=a$+Chr$(c)
Next
NPrint "The alphabet: ",a$
End
