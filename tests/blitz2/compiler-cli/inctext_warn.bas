; blitz2-compiler: an INCLUDE of a text file (extension #1281) is tokenised
; as TED loads a source - with -r the executable is the one of incwarn,
; whose include is the same file tokenised; a warning inside it is placed
; at its name and line (#1276): incwarn_inc.bas:3, datafrac; return code 5.
; The original refuses an ASCII include (docs/documentation.md:194), its
; declared deviation; the port before #1281 failed with "Garbage at End of
; Line" at the INCLUDE line (inctext_warn.bas:9)
Restore d
Include "incwarn_inc.bas"
Read a.b
NPrint a
End
