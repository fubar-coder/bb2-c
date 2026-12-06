; blitz2-compiler: an error inside a tokenised include (extension #1276) -
; the console shows the include's name and line, incerr_inc.bb2:3, and
; "Syntax Error"; no executable, return code 10.  The original keeps no line
; count per include and names the line of the INCLUDE in the main source
; (incerr.bas:7), its declared deviation
NPrint "zero"
Include "incerr_inc.bb2"
End
