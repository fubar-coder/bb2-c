; dcb-backslash - a Dc.b string keeps every byte as written: a backslash is
; no escape (the escapes are AB3 mode's, spec ab3-compat/strings). The case
; prints the string (asserted in dcb-backslash.test.toml).
.v
Dc.b "V\\__VER_MAJOR.\\__VER_MINOR [\\41] [\\__DATE__]",0
!TestCase{dcb_backslash}
  NPrint Peek$(?v)
!EndTestCase
