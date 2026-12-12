; const-point-token-field.test/tokejsr-and-quick.bas: a constant with a point inside
; the Quick range as the right operand of AND in a token number: its whole
; part is taken ($c003 AND 32767 is the token $4003; the originals refuse it)
TokeJsr $c003 AND 32767.0
End
