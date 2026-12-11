; warn_quickwrap - the warning quickwrap (change type-system-rework, spec
; compiler/warnings, "A whole constant that wraps in a Quick warns"): a
; whole constant or constant expression under a Quick destination or a
; typed Quick parameter whose value loses bits in the wrap gives the
; warning: a pattern of more than 16 bits ($10000, $FFFF+1), a decimal one
; beyond -32768..32767 (40000, 32768, -32769). A constant with a $ or %
; number in it is a pattern, also a mixed one ($7FFF+1, the user's
; decision of 2026-12-10, Q20 of decimal-constant-intent), and so is a
; #constant whose definition has one (#wqw_big warns, #wqw_hires and
; #wqw_m: $7FFF+1 do not), else decimal (#wqw_d). A pattern that fits 16
; bits ($8000, $FFFF, $FF00 OR $FF, $7FFF+1, #wqw_hires, #wqw_hires OR $FF,
; #wqw_m, #wqw_p), a constant in the Quick range and a whole value known
; only at run time (fl=l, w AND $fffc) give none; a left shift of a whole
; constant at the top (1 LSL 16) warns by its value (Q15). A lone decimal
; literal beyond the Long range warns by its written value (#1328:
; 2147483648, 4294967295; $FFFFFFFF none).
; The wrapped values are the conversion's (tests/blitz2/expr-tsr-conv-quick).
#wqw_hires=$8000
#wqw_big=$10000
#wqw_d=40000
#wqw_m=$7FFF+1
#wqw_p=#wqw_hires OR $FF
Statement wqw_pq{x.q}
  SHARED wqw_p.q
  wqw_p=x
End Statement
; the case quickwrap
  l.l=100000 : w.w=-3
  fl.q=$10000
  fl=40000
  fl=32768
  fl=-32769
  fl=$7FFF+1
  fl=$FFFF+1
  wqw_pq{%10000000000000000}
  fl=#wqw_big
  fl=#wqw_d
  fl=#wqw_m
  fl=1 LSL 16
  fl=$8000
  fl=$FFFF
  fl=$FF00 OR $FF
  fl=-32768
  fl=l
  mx.q=w AND $fffc
  wqw_pq{$FFFF}
  fl=#wqw_hires
  fl=#wqw_hires OR $FF
  fl=#wqw_p
  fl=2147483648
  fl=4294967295
  fl=$FFFFFFFF
  NPrint Peek.l(&fl)
  NPrint Peek.l(&mx)
  NPrint Peek.l(&wqw_p)
End
