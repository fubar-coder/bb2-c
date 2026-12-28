; intrinsic-len-lib - Len and Asc where they are not intrinsics (compiler-
; intrinsics, openspec/specs/compiler/intrinsics): an argument that is
; built in the work area, and the library called ("calls": the JSRs of the
; statement, the copies copstring and the calls of the libraries; Len
; itself is inline code of the library, two instructions without a JSR).
; The cases: an expression, a function result, a literal, a string variable
; named without $ (a type suffix .s).  The counts and values are those of
; the build before the intrinsics.  Without and with runtime error checking
; (the axis runtime-errors of intrinsic-len-lib.test.toml).  A variable, an
; element, a field: intrinsic-len, intrinsic-asc, intrinsic-len-path.
; jsrs{a,b}: the JSR instructions ($4EB9) of the code from label a to
; label b
Function.l jsrs{a.l,b.l}
  n.l=0
  While a<b
    If Peek.w(a)=$4EB9
      n=n+1 : a=a+4
    EndIf
    a=a+2
  Wend
  Function Return n
End Function
DEFTYPE .l

!TestCase{calls}
  c=0
  a$="hello" : b$="world!"
  v.s="dot"
.a1
  c=Len(a$+b$)
.a2
  !CheckEq{c,11,"len_expression"}
  !CheckEq{jsrs{?a1,?a2},2,"len_expression_calls"}
.b1
  c=Len(Left$(a$,2))
.b2
  !CheckEq{c,2,"len_function"}
  !CheckEq{jsrs{?b1,?b2},2,"len_function_calls"}
.c1
  c=Len("literal")
.c2
  !CheckEq{c,7,"len_literal"}
  !CheckEq{jsrs{?c1,?c2},1,"len_literal_calls"}
.h1
  c=Len(v)
.h2
  !CheckEq{c,3,"len_suffix"}
  !CheckEq{jsrs{?h1,?h2},1,"len_suffix_calls"}
.i1
  c=Asc(a$+b$)
.i2
  !CheckEq{c,104,"asc_expression"}
  !CheckEq{jsrs{?i1,?i2},3,"asc_expression_calls"}
.j1
  c=Asc(Mid$(b$,2))
.j2
  !CheckEq{c,111,"asc_function"}
  !CheckEq{jsrs{?j1,?j2},3,"asc_function_calls"}
.k1
  c=Asc("literal")
.k2
  !CheckEq{c,108,"asc_literal"}
  !CheckEq{jsrs{?k1,?k2},2,"asc_literal_calls"}
.p1
  c=Asc(v)
.p2
  !CheckEq{c,100,"asc_suffix"}
  !CheckEq{jsrs{?p1,?p2},2,"asc_suffix_calls"}
!EndTestCase
