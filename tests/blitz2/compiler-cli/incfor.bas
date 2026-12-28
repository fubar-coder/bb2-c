; blitz2-compiler: the warnings and the error about a jump inside an include
; that are found further down (#1440): the console shows the include's name and
; the line of the jump, also when its label stands in the main source, and
; not the line of the INCLUDE, which the editor shows
n=3
Include "incfor_inc.bas"
.mainout
End
