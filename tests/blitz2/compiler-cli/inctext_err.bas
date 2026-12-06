; blitz2-compiler: an INCLUDE of a text file (extension #1281) is tokenised
; as TED loads a source; an error inside it is placed at its name and line
; (#1276): inctext_err_inc.bas:3 and "Syntax Error"; no executable, return
; code 10.  The original refuses an ASCII include (the manual's rule,
; docs/documentation.md:194), its declared deviation; the port before #1281
; failed with "Garbage at End of Line" at the INCLUDE line (inctext_err.bas:8)
NPrint "zero"
Include "inctext_err_inc.bas"
End
