; expr-string-len-error - Len and Asc of an element keep its runtime checks
; (change string-direct-paths, specs/compiler/intrinsics)
DEFTYPE .l
NEWTYPE .rec
  n.w
  s$
End NEWTYPE

!TestCase{len_element}
  Dim a$(3)
  i=9
  !ExpectError{"Array Subscript out of Range"}
  c=Len(a$(i))
!EndTestCase

!TestCase{asc_element}
  Dim b$(3)
  i=9
  !ExpectError{"Array Subscript out of Range"}
  c=Asc(b$(i))
!EndTestCase

!TestCase{len_arrayfield}
  Dim va.rec(3)
  i=9
  !ExpectError{"Array Subscript out of Range"}
  c=Len(va(i)\s)
!EndTestCase

!TestCase{len_list}                    ; a list without a current element
  Dim List sl.rec(3)
  !ExpectError{"No Current List Item"}
  c=Len(sl()\s)
!EndTestCase

!TestCase{asc_list}
  Dim List sm.rec(3)
  !ExpectError{"No Current List Item"}
  c=Asc(sm()\s)
!EndTestCase
