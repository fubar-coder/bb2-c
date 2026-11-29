; warn-quickwrap - the warning quickwrap (change type-system-rework, spec
; compiler/warnings, "A whole constant that wraps in a Quick warns"): a
; whole constant or constant expression under a Quick destination or a
; typed Quick parameter whose value loses bits in the wrap gives the
; warning: a $ or % pattern of more than 16 bits ($10000), a decimal one
; beyond -32768..32767 (40000, 32768, -32769, $7FFF+1). A #constant is a
; pattern when its value comes only from $ and % constants (#wqw_big
; warns, #wqw_hires does not), else decimal (#wqw_d, #wqw_m: $7FFF+1). A
; pattern that fits 16 bits ($8000, $FFFF, $FF00 OR $FF, #wqw_hires,
; #wqw_hires OR $FF, #wqw_p), a constant in the Quick range and a whole
; value known only at run time (fl=l, w AND $fffc) give none; a left shift
; of a whole constant at the top (1 LSL 16) warns by its value (Q15).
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
!TestCase{quickwrap}
  l.l=100000 : w.w=-3
  fl.q=$10000
  fl=40000
  fl=32768
  fl=-32769
  fl=$7FFF+1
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
  !CheckEq{Peek.l(&fl),$80FF0000,"pattern_constant"}
  !CheckEq{Peek.l(&mx),$FFFC0000,"mx_and"}
  !CheckEq{Peek.l(&wqw_p),$FFFF0000,"parameter"}
!EndTestCase
