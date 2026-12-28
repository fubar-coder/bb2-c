; printlib-strstr-popoutput (#1412) - in the original, Str$ and
; UStr$ install their output handler with inputoutputlib's dosetout and
; take it away with dosetout again: each call pushes the channel it
; replaces, so every Str$ leaves two entries on the output stack, the
; previous channel and then its own handler.  A PopOutput after a Str$
; therefore makes Str$'s handler the output: everything printed after it
; is copied to a3, the string work pointer, and never reaches the
; console (or the file, window ...).
; Here: DefaultOutput (pushes the console), Str$(5), PopOutput, NPrint
; "b", then DefaultOutput again so that "c" is printed in any case.
; Correct: PopOutput goes back to the channel before DefaultOutput (the
; console): "a", "b" and "c" are printed.
DEFTYPE .l

!TestCase{pop_after_str}
  NPrint "a"
  DefaultOutput
  s$=Str$(5)
  PopOutput
  NPrint "b"
  DefaultOutput
  NPrint "c"
  !CheckStrEq{s$,"5","str"}
!EndTestCase
