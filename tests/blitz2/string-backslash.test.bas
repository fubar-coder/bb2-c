; string-backslash - a string literal keeps every byte as written: a
; backslash is no escape (the escapes are AB3 mode's, spec
; ab3-compat/strings). The case prints the string (asserted in
; string-backslash.test.toml).
!TestCase{string_backslash}
  NPrint "> [\\41] [\\n] [\\__THIS_FUNCTION]"
!EndTestCase
