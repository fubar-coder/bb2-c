; blitz2-compiler: an error inside an include after the include it includes
; has ended (extension #1276) - incnest_out_inc.bb2 includes incwarn_inc.bb2
; in its line 3 and has the error in its line 4: the console shows
; incnest_out_inc.bb2:4 and "Syntax Error" (the inner include's warning
; first, incwarn_inc.bb2:3); no executable, return code 10.  The original
; names the line of the INCLUDE in the main source (incnest_out.bas:9), its
; declared deviation
NPrint "zero"
Include "incnest_out_inc.bb2"
End
