; compiler-macro-cmake-rest (#1354) - expandmax reads the name of a macro
; call with makename, which skips the blanks after the name; when they end
; in a constant maker ~expr~, getchar has already replaced it by its
; decimal text in cmakebuff, and bakup leaves srcptr there. expandmax takes
; that text for the rest of the line: a macro call behind the constant
; (!p ~1~!q) stays unexpanded and the statement is a Syntax Error; the real
; rest of the line is reached only through cmakea5 at the end of the text,
; and from the second expansion of a line on, cmakea5 points into the
; previous expansion buffer, which the same round frees: the rest is read
; from freed memory (in the port Syntax Error or Garbage at End of Line,
; the originals happen to read it intact).
; Correct: ~1~!q is the same as 1!q; the constant only inserts its text,
; a macro call behind it is expanded, nothing is read from freed memory.
DEFTYPE .l
Macro p
Abs(Abs(
End Macro
Macro q
))
End Macro
Macro m
v+
End Macro
Macro a8
Abs(Abs(Abs(Abs(Abs(Abs(Abs(Abs(
End Macro
Macro t
v+v+v+v+v+v+v+v+v+v+v+v+v+v+v+v+
End Macro

!TestCase{macro_after}
  v = 1
  c = !p 1!q
  b = !p ~1~!q
  !CheckEq{b,c,"plain_form"}
  !CheckEq{b,1,"value"}
  b = !p ~1~)) + !m 2
  !CheckEq{b,4,"later_call"}
  b = !p ~2+3~!q + !p ~4~!q
  !CheckEq{b,9,"two_constants"}
!EndTestCase

!TestCase{freed_line}
  v = 1
  b = !a8!a8 ~1~))))))))))))))))
  !CheckEq{b,1,"a8_twice"}
  b = !t!t!t!t!t ~1~
  !CheckEq{b,81,"t_five"}
  b = !t!t!t!t!t ~1~ + 2
  !CheckEq{b,83,"t_five_more"}
!EndTestCase
