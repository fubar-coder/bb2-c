; expr-print-cmp-typeword (#1272) - a string comparison inside an argument
; of unknown type (Print, NPrint, Str$) after another string of the same
; statement: the type word of the argument is pushed before the string
; work pointer the comparison left on the stack is removed, so the type
; word is lost and the library reads the low word of the pointer as the
; type (Fixed (#1272): the pointer is removed first).  The cases print a
; comparison times a factor, so the value is not 0 or -1 and is cut or
; shifts the later items when the type is lost; the last case is the pure
; comparison (the unchanged case: the original prints it right unless the
; low word of its pointer is 3 to 7).
; The original (blitz2 1.95 and 2.10) prints "-447" for -300, 967 for -100000
; and "-637" for -1.5, and drops the rest of the line (a Byte, a Long or a
; Float where the type word is missing); the Byte reading is stable, the
; address of the string buffer only matters for a stale word of 2 to 7.
; Correct: the values of the expressions (Fixed (#1272)).
!TestCase{print_word}
  a$="Hello" : b$="World"
  NPrint "w ",(a$<b$)*300,"|end"
!EndTestCase

!TestCase{print_long}
  a$="Hello" : b$="World"
  NPrint "l ",(a$<b$)*100000,"|end"
!EndTestCase

!TestCase{print_float}
  a$="Hello" : b$="World"
  NPrint "f ",(a$<b$)*1.5,"|end"
!EndTestCase

!TestCase{print_str}
  a$="Hello" : b$="World"
  NPrint "s ",Str$((a$<b$)*300),"|end"
!EndTestCase

!TestCase{print_pure}
  a$="Hello" : b$="World"
  NPrint "c ",a$<b$,"|",a$=a$,"|",a$>b$,"|end"
!EndTestCase
