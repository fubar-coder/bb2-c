; string-backslash - a string literal keeps every byte as written: a
; backslash is no escape (as in Blitz Basic 2; the escapes are
; AmiBlitz3's). The case prints the string (asserted in
; string-backslash.test.toml).
!TestCase{string_backslash}
  NPrint "> [\\41] [\\n] [\\__THIS_FUNCTION]"
!EndTestCase
