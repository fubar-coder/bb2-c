; blitz2-compiler: an error inside an include of an include (extension
; #1276) - incnest_inc.bb2 includes incerr_inc.bb2 in its line 3, whose
; line 3 has the error: the console shows the inner include's place,
; incerr_inc.bb2:3, and "Syntax Error"; no executable, return code 10.  The
; original names the line of the outer INCLUDE in the main source
; (incnest.bas:8), its declared deviation
NPrint "zero"
Include "incnest_inc.bb2"
End
