; warn_decpattern - the warning decpattern (spec compiler/warnings, "A
; decimal constant compared as a bit pattern warns"; the user's decisions
; of 2026-12-10, "Q18: Ja, guter Vorschlag, dritte Variante", "decpattern
; (Recommended)", "Ja, genau so meine ich das"): a whole constant in decimal
; (a literal, a whole value with a point, a calculation, also one with a
; point of denominator 1, 36863.5+0.5, a decimal # constant) that =, <> or
; a Case of a Byte, Word or Long Select reads as the bit pattern (D-057:
; 128..255 beside a Byte, 32768..65535 a Word, 2147483648..4294967295 a
; Long), one warning per expression; also the calculations with a point of
; a whole value once compared as Floats (36864.0+0) and a whole value with
; a point beside a Long (4294967294.0, 4294967293.5+0.5, the Case; #1334).  None for a $ or % constant (also a
; mixed one, a # constant from a mixed definition), one inside the signed
; or outside the unsigned range of the width, one not whole, an ordering
; comparison and a value known at run time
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
  r=(w=36863.5+0.5)
  r=(w<>36863.5+0.5)
  r=(w=40000-3136)
  r=(a=199.5+0.5)
  Select w
    Case 36863.5+0.5 : r=6
  End Select
  Select a
    Case 199.5+0.5 : r=7
  End Select
  r=(w=100)
  r=(w=-5)
  r=(w=99.5+0.5)
  r=(w=$8FFF+1)
  r=(w=70000)
  r=(w=4294967295)
  r=(w=36864.5)
  r=(w=36864.0+0)
  r=(w=73728.0/2)
  r=(w=36864.0*1)
  l=-2
  r=(l=4294967294.0)
  r=(l=4294967293.5+0.5)
  Select l
    Case 4294967294.0 : r=8
  End Select
  NPrint r
End
