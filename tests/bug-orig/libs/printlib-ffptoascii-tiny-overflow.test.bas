; printlib-ffptoascii-tiny-overflow (#241) - the fixed point form of
; ffptoascii (FloatMode -1, or any Format string) writes the digits of a
; number below 1E-17 behind its 50 byte buffer, into the first entry
; (1E19) of the table of powers of ten behind it: numbers of 1E18 and
; more print wrong digits afterwards.
; Here two tiny numbers with FloatMode -1, then 1E18, 5E18 and the
; largest FFP number ($FFFFFF7F, 9.223371E+18) in the normal form.
; Correct: the tiny numbers in full and the large ones as without them.
DEFTYPE .l

!TestCase{tiny_overflow}
  f.f=0
  FloatMode -1
  Poke.l &f,$80000080 : a$=Str$(f) : NPrint "a <",f,">"
  Poke.l &f,$C0000002 : b$=Str$(f) : NPrint "b <",f,">"
  FloatMode 0
  c$=Str$(1E+18) : d$=Str$(5E+18)
  Poke.l &f,$FFFFFF7F : e$=Str$(f)
  NPrint "c <",1E+18,"> <",5E+18,"> <",f,">"
  !CheckStrEq{a$,"-.00000000000000000002710505","tiny_negative"}
  !CheckStrEq{b$,".0000000000000000001626303","tiny"}
  !CheckStrEq{c$,"1E+18","e18"}
  !CheckStrEq{d$,"5E+18","five_e18"}
  !CheckStrEq{e$,"9.223371E+18","largest"}
!EndTestCase
