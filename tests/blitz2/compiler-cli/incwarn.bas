; blitz2-compiler: a warning inside a tokenised include (extension #1276) -
; the console shows incwarn_inc.bb2:3, the warning and its name datafrac;
; the executable is written, return code 5 (with -r the executable of
; inctext_warn, whose include is the same file as text).  The original
; keeps no line count per include and names the line of the INCLUDE in the
; main source (incwarn.bas:8), its declared deviation
Restore d
Include "incwarn_inc.bb2"
Read a.b
NPrint a
End
