; const-point-token-field (#1355) - a literal with a point whose value is
; whole is taken as its whole value in the array size of a NewType field
; (a.b[2.0], a.b[3 AND 2.0]) and in the token and form number of TokeJsr,
; ALibJsr and BLibJsr (TokeJsr 49155.0 is TokeJsr $c003, TokeJsr
; $c003,0.0 is TokeJsr $c003,0), as it is in every other constant
; evaluation (#1297; spec compiler/expression-types, "A constant
; evaluation keeps its values and errors").  The port refused the
; whole value there by the flag of the last literal read ("Fractions Not
; allowed in Constants", "Illegal TokeJsr token number"; a.b[2.0 AND 3]
; was taken, a.b[3 AND 2.0] was not).  A value that is not whole
; (a.b[2.5], TokeJsr 1.5) and a negative token number (TokeJsr -1.0, beyond
; 65535 as an unsigned value) stay refused.  A constant with a point
; beyond the Quick range as the right operand of a bit operator or a shift
; ($c003 AND 65535.0, 1 LSL 65535.0) is "Illegal Constant Expression", the
; originals' message (the port said "Illegal Operator for Type"); as the
; left operand (65535.0 AND $c003) it stays "Illegal Operator for Type", as
; in the originals; inside the Quick range ($c003 AND 32767.0) its whole
; part is taken.  The data sources of const-point-token-field.test/.  The originals refuse each literal with a
; point in a constant evaluation ("Illegal Constant Expression"; a
; declared deviation of the port, docs/blitz2/deviations.md), so the test
; has port cells only.
; Correct: both fields have 2 elements (SizeOf .f1 = SizeOf .f2 = 6 with
; the long beside them), the data sources compile or end with the message
; named in the toml file.
NEWTYPE .f1
a.b[2.0]
b.l
End NEWTYPE
NEWTYPE .f2
a.b[3 AND 2.0]
b.l
End NEWTYPE
NEWTYPE .f3
a.b[2 AND 3.0]
b.l
End NEWTYPE

!TestCase{field_size}
  !CheckEq{SizeOf .f1,6,"point"}
  !CheckEq{SizeOf .f2,6,"and_point_last"}
  !CheckEq{SizeOf .f3,6,"and_point_first"}
!EndTestCase
