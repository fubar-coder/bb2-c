; const-point-token-field.test/field-frac.bas: a literal with a point whose value is
; not whole as the array size of a NewType field: "Illegal Constant Expression"
; (as before the fix and in the originals)
NEWTYPE .t
a.b[2.5]
End NEWTYPE
End
