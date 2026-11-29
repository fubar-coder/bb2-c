; warn-quickwrap - the warning quickwrap (change type-system-rework, spec
; compiler/warnings, "A whole constant that wraps in a Quick warns"): a
; whole constant or constant expression under a Quick destination or a
; typed Quick parameter whose value loses bits in the wrap gives the
; warning: a $ or % pattern of more than 16 bits ($10000), a decimal one
; beyond -32768..32767 (40000, 32768, -32769, $7FFF+1). A pattern that
; fits 16 bits ($8000, $FFFF, $FF00 OR $FF), a constant in the Quick range
; and a whole value known only at run time (fl=l, w AND $fffc) give none;
; a left shift at the top (1 LSL 16) gives only shiftwrap.
; The wrapped values are the conversion's (tests/blitz2/expr-tsr-conv-quick).
Statement wqw_pq{x.q}
  SHARED wqw_p.q
  wqw_p=x
End Statement
!TestCase{quickwrap}
  l.l=100000 : w.w=-3
  fl.q=$10000
  fl=40000
  fl=32768
  fl=-32769
  fl=$7FFF+1
  wqw_pq{%10000000000000000}
  fl=1 LSL 16
  fl=$8000
  fl=$FFFF
  fl=$FF00 OR $FF
  fl=-32768
  fl=l
  mx.q=w AND $fffc
  wqw_pq{$FFFF}
  !CheckEq{Peek.l(&mx),$FFFC0000,"mx_and"}
  !CheckEq{Peek.l(&wqw_p),$FFFF0000,"parameter"}
!EndTestCase
