; warn_decpattern - the warning decpattern (spec compiler/warnings, "A
; decimal constant compared as a bit pattern warns"; the user's decisions
; of 2026-12-10, "Q18: Ja, guter Vorschlag, dritte Variante", "decpattern
; (Recommended)"): a whole constant written in decimal (a literal, a whole
; value with a point, a calculation, a decimal # constant) that =, <> or
; the Case of a Byte, Word or Long Select reads as the bit pattern of the
; width (D-057: 128..255 beside a Byte, 32768..65535 beside a Word,
; 2147483648..4294967295 beside a Long), one warning per expression.  None
; for a $ or % constant (also a mixed calculation, a # constant from a
; mixed definition), a constant inside the signed range or outside the
; unsigned range of the width, an ordering comparison and a value known at
; run time
#tag=$80080000
#x=$8000+12
#kd=36864
  w.w=$9000 : l.l=-1 : a.b=-56 : r.l=0
  r=(w=36864)
  r=(l=4294967295)
  r=(l<>2147483647+1)
  r=(a=200)
  r=(w=36864.0)
  r=(w=#kd)
  Select a
    Case 200 : r=1
    Default : r=2
  End Select
  Select l
    Case 4294967295 : r=3
  End Select
  If w=36864 Then NPrint "a"
  r=(w=$9000)
  r=(l=#tag+11)
  r=(w=-28672)
  r=(w<36864)
  r=(l=4294967296)
  r=(l=$FFFFFFFF)
  r=(w=#x)
  r=(a+0=200)
  r=(w=l)
  Select w
    Case $9000 : r=4
    Case 65536 : r=5
  End Select
  NPrint r
End
