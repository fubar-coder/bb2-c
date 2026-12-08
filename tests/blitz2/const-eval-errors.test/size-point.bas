; const-eval-errors.test/size-point.bas: a literal with a point as the array size of a NewType
; field: its value is not whole, "Illegal Constant Expression" as in the
; originals (#1297)
NEWTYPE .t
a.w[2.5]
End NEWTYPE
End
