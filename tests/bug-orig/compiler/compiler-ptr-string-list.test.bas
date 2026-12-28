; compiler-ptr-string-list - #1455: a string assigned in a procedure through a
; pointer to a global variable (a field of a NewType) is taken from the
; procedure's list of local memory: the compiler chooses the list by where
; the pointer is stored (varmode), not by where the string is.  Memory of
; the global list is freed from the local one (memlib: "Unable to Free
; Memory", TRAP #0) as soon as the new string is longer than the old one.
; Correct: the string of the global variable is replaced.
DEFTYPE .l
NEWTYPE .strfield
  n.w
  s$
End NEWTYPE

Statement setshort{*p.strfield}
  *p\s="xy"
End Statement

Statement setlong{*p.strfield}
  *p\s="a longer string than hello"
End Statement

!TestCase{pointer_to_global}
  g.strfield\s="hello"
  setshort{&g}
  !CheckStrEq{g\s,"xy","reused"}
  setlong{&g}
  !CheckStrEq{g\s,"a longer string than hello","replaced"}
!EndTestCase
