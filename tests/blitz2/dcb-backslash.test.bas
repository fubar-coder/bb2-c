; dcb-backslash - a Dc.b string keeps every byte as written: a backslash is
; no escape (as in Blitz Basic 2; the escapes are AmiBlitz3's). The case
; prints the string (asserted in dcb-backslash.test.toml).
.v
Dc.b "V\\__VER_MAJOR.\\__VER_MINOR [\\41] [\\__DATE__]",0
!TestCase{dcb_backslash}
  NPrint Peek$(?v)
!EndTestCase
