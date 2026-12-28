; expr-string-link.test/newvar.bas: the first string of the program is joined
; with a variable that is new there, so the library of the work area is in
; the program before the assignment is found to need none; the print and
; the last assignment use it
c$="x"+n$
d$="y"+c$
NPrint "text"
e$=d$+"a"+c$
NPrint e$
End
