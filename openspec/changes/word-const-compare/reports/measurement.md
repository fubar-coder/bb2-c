# Measurement (task 1.1, decision point 1.2)

Measured 2026-12-09 on main 3f01025e4 (the port) and on the originals
blitz2 1.95 (built from `blitz2.s`, cell `orig195,cd`) and the CD's blitz2
2.10 (cell `orig210,cd`), with the draft test
`tests/bug-orig/compiler/compiler-word-const-compare.test.bas` (task 1.1,
not committed: see "Outcome") and three scratch programs for the Byte
`Case`, a `Case` range and a `Case` list. The port ran in the cells
`port,clib` and `port,cd`; both give the same results.

## Outcome: the decision point stops (task 1.2)

The `=`/`<>` part of #1298 is confirmed: every form fails in the port
and in both originals the same way, 1.95 and 2.10 agree, the Long
controls pass. Two findings hit the stop list of task 1.2 (design D1, D3):

1. **`Case` matches in the original, for Word and Byte.** Both originals
   match `Select w : Case $9000` (w=$9000; also `Case 36864`, `Case #kw`,
   `Case $8000+$1000`, `Case 36864.0`) and `Select a : Case $90`
   (a=$90; also `Case 144.0`, `Case $80+$10`, `Case 200` with b=200,
   `Case #kb`, and `Case 255` with b=-1 before `Case -1`). The original's
   `docase` converts the Case to the Select's type (`bakeval` with the
   Select's type, then `selcomb`/`selcomw`, blitz2.s:13023-13026,
   :13130-13165), so the bits meet. The port does not match them since
   #1238's fix (`selwidecase` compares in the wider type). So the row of
   #1238 in `docs/blitz2/deviations.md` is right ("a `Case` is evaluated
   in the type of the `Select` value and so converted to it"), and the
   statement in proposal.md and design.md ("`Select a : Case $90` ...
   matches neither in the port nor in the originals", the #978 width
   analysis of 2026-12-09) is wrong. The `Case` part of #1298 and #1302
   are not original bugs: they are a change of behaviour that #1238's fix
   brought into the port (a port regression for these constants). The
   originals also match the controls `Case $FF90` (a=$90), `Case 144.5`
   (a=$90), `Case 36864.5` (w=$9000) and `Case 65536` (w=0): #1238's
   original bug, which stays fixed.
2. **The point form beyond the Quick range is a Float comparison**
   (design D3, as design.md "Context" presumed): a lone literal written
   with a point (`w=36864.0`, `3.6864E4`) is compared by SPFlt of the Word
   and SPCmp with the FFP constant $90000050; `p5encode` takes its early
   FFP branch (a literal with a point of Float class) before the #978
   sign extension. Writing it as the Word/Long comparison needs a change
   of the comparison's type (the typing pass's record of the operator),
   not only a mark on the constant. Per D3 this is a Decide: the Word/Long
   comparison with a typing change, or the fallback D3 names (keep the
   Float comparison with the exact FFP value of -28672, $900000D0). A
   fold with a point whose value is whole (`36863.5+0.5`, `18432*2.0`) is
   already a Long comparison (`cmp.l #36864`) and needs only the mark.

Not on the stop list: 1.95 and 2.10 give identical results in every case;
the Long controls pass in the port; no original refuses a form; `Case`
has neither a range nor a list form (D7: no question).

## Table

Port = port,clib and port,cd (identical); 1.95 = orig195,cd; 2.10 =
orig210,cd. "ok" = the expected value of the test, else the value
measured. Code = the port's code for the comparison (from the executable
of the run): `L` a Long comparison `ext.l` of the Word and `cmp.l` with
the constant as a positive Long ($00009000; the path ETY_COMPARE or
ETY_EXACT in Long, not told apart by the code), `W` a Word comparison
(`cmp.w`), `F` a Float comparison (SPFlt of the Word, SPCmp with the FFP
constant). w=$9000 (-28672) unless named.

### `=` and `<>` (cases word_const, word_const_fold, word_const_point)

| check | expression | expected | port | 1.95 | 2.10 | code |
|---|---|---|---|---|---|---|
| eq_hex | `w=$9000` | -1 | 0 | 0 | 0 | L |
| eq_dec | `w=36864` | -1 | 0 | 0 | 0 | L |
| eq_negative | `w=-28672` | -1 | ok | ok | ok | W |
| const_left | `$9000=w` | -1 | 0 | 0 | 0 | L |
| const_left_dec | `36864=w` | -1 | 0 | 0 | 0 | L |
| ne_hex | `w<>$9000` | 0 | -1 | -1 | -1 | L |
| ne_left | `$9000<>w` | 0 | -1 | -1 | -1 | L |
| ne_dec | `w<>36864` | 0 | -1 | -1 | -1 | L |
| if_eq | `If w=$9000` | -1 | 0 | 0 | 0 | L |
| if_left | `If $9000=w` | -1 | 0 | 0 | 0 | L |
| if_ne | `If w<>$9000` | 0 | -1 | -1 | -1 | L |
| if_negative | `If w=-28672` | -1 | ok | ok | ok | W |
| less_40000 | `w<40000` | -1 | ok | ok | ok | L |
| greater_32767 | `w>32767` | 0 | ok | ok | ok | W |
| greater_left | `$9000>w` | -1 | ok | ok | ok | L |
| arith | `x.l=w+$9000` | 8192 | ok | ok | ok | Long add |
| assign_word | `v.w=$9000` | -28672 | ok | ok | ok | - |
| named_eq | `w=#kw` (#kw=$9000) | -1 | 0 | 0 | 0 | L |
| named_left | `#kw=w` | -1 | 0 | 0 | 0 | L |
| named_ne | `w<>#kw` | 0 | -1 | -1 | -1 | L |
| named_if | `If w=#kw` | -1 | 0 | 0 | 0 | L |
| eq_add | `w=$8000+$1000` | -1 | 0 | 0 | 0 | L |
| eq_sub | `w=$A000-$1000` | -1 | 0 | 0 | 0 | L |
| eq_and | `w=($9000 AND $FFFF)` | -1 | 0 | 0 | 0 | L |
| left_add | `$8000+$1000=w` | -1 | 0 | 0 | 0 | L |
| ne_add | `w<>$8000+$1000` | 0 | -1 | -1 | -1 | L |
| ne_left (fold) | `$8000+$1000<>w` | 0 | -1 | -1 | -1 | L |
| if_eq (fold) | `If w=$8000+$1000` | -1 | 0 | 0 | 0 | L |
| if_left (fold) | `If $A000-$1000=w` | -1 | 0 | 0 | 0 | L |
| less_fold | `w<$8000+$1E40` | -1 | ok | ok | ok | L |
| fold_32767 | `b=$7000+$0FFF` (b=32767) | -1 | ok | ok | ok | W |
| fold_65536 | `c=$8000+$8000` (c=0) | 0 | ok | ok | ok | L |
| fold_65536_ne | `c<>$8000+$8000` | -1 | ok | ok | ok | L |
| eq_point | `w=36864.0` | -1 | 0 | 0 | 0 | F |
| eq_point_left | `36864.0=w` | -1 | 0 | 0 | 0 | F |
| ne_point | `w<>36864.0` | 0 | -1 | -1 | -1 | F |
| ne_point_left | `36864.0<>w` | 0 | -1 | -1 | -1 | F |
| eq_fold_sum | `w=36863.5+0.5` | -1 | 0 | 0 | 0 | L |
| eq_fold_mul | `w=18432*2.0` | -1 | 0 | 0 | 0 | L |
| eq_exponent | `w=3.6864E4` | -1 | 0 | 0 | 0 | F |
| eq_exponent_left | `3.6864E4=w` | -1 | 0 | 0 | 0 | F |
| if_eq (point) | `If w=36864.0` | -1 | 0 | 0 | 0 | F |
| if_ne (point) | `If w<>36864.0` | 0 | -1 | -1 | -1 | F |
| quick_eq | `rq.q=(w=36864.0)` | -1 | 0 | 0 | 0 | F |
| control_half | `w=36864.5` | 0 | ok | ok | ok | F |
| control_half_ne | `w<>36864.5` | -1 | ok | ok | ok | F |
| control_19000 | `w=$19000` | 0 | ok | ok | ok | L |
| less_point | `w<40000.0` | -1 | ok | ok | ok | F |
| point_32767 | `b=32767.0` (b=32767) | -1 | ok | ok | ok | W |
| point_65536 | `c=65536.0` (c=0) | 0 | ok | ok | ok | F |

### Surroundings and element forms (case word_const_around)

| check | form | expected | port | 1.95 | 2.10 | code |
|---|---|---|---|---|---|---|
| word_dest | `xw.w=(w=$9000)` | -1 | 0 | 0 | 0 | L |
| quick_dest | `rq.q=(w=$9000)` | -1 | 0 | 0 | 0 | L |
| float_dest | `rf.f=(w=$9000)` | -1 | 0 | 0 | 0 | L |
| float_dest_ne | `rf=(w<>$9000)` | 0 | -1 | -1 | -1 | L |
| parameter | `fpar{w=$9000}` (a Long parameter) | -1 | 0 | 0 | 0 | L |
| array_element | `aw(1)=$9000` | -1 | 0 | 0 | 0 | L |
| array_element_left | `$9000=aw(1)` | -1 | 0 | 0 | 0 | L |
| array_element_point | `aw(1)=36864.0` | -1 | 0 | 0 | 0 | F |
| field | `s\w=$9000` | -1 | 0 | 0 | 0 | L |
| field_point | `s\w=36864.0` | -1 | 0 | 0 | 0 | F |
| function_result | `fword{}=$9000` | -1 | 0 | 0 | 0 | L |
| function_result_ne | `$9000<>fword{}` | 0 | -1 | -1 | -1 | L |
| function_result_point | `fword{}=36864.0` | -1 | 0 | 0 | 0 | F |
| peek | `Peek.w(&w)=$9000` | -1 | 0 | 0 | 0 | L |
| peek_point | `Peek.w(&w)=36864.0` | -1 | 0 | 0 | 0 | F |
| until_count | `Until w=$9000 OR n>300` from -28700 | 28 | 301 | 301 | 301 | L |
| until_point | `Until 36864.0=w OR n>300` | 28 | 301 | 301 | 301 | F |
| while_count | `While w<>$9000 AND n<=300` | 28 | 301 | 301 | 301 | L |

### Boundaries (case word_const_bounds)

| check | expression | expected | port | 1.95 | 2.10 | code |
|---|---|---|---|---|---|---|
| eq_32767 | `w=32767` (w=32767) | -1 | ok | ok | ok | W |
| eq_32768 | `w=32768` (w=-32768) | -1 | 0 | 0 | 0 | L |
| eq_8000 | `w=$8000` (w=-32768) | -1 | 0 | 0 | 0 | L |
| eq_65535 | `w=65535` (w=-1) | -1 | 0 | 0 | 0 | L |
| eq_ffff_left | `$FFFF=w` (w=-1) | -1 | 0 | 0 | 0 | L |
| eq_minus1 | `w=-1` (w=-1) | -1 | ok | ok | ok | W |
| eq_65536 | `w=65536` (w=0) | 0 | ok | ok | ok | L |
| ne_65536 | `w<>65536` (w=0) | -1 | ok | ok | ok | L |

### `Case` of a Word `Select` (case word_const_case; r=1 matched, r=2 Default)

| check | Case | expected | port | 1.95 | 2.10 | port's path |
|---|---|---|---|---|---|---|
| case_hex | `Case $9000` | 1 | 2 | ok | ok | `selcasefits` false, `selwidecase` Long (`ext.l` of the Select's value, `cmp.l #$00009000`) |
| case_dec | `Case 36864` | 1 | 2 | ok | ok | as case_hex |
| case_named | `Case #kw` | 1 | 2 | ok | ok | as case_hex |
| case_fold | `Case $8000+$1000` | 1 | 2 | ok | ok | as case_hex |
| case_point | `Case 36864.0` | 1 | 2 | ok | ok | `selwidecase` Float (SPFlt of the Select's value, `cmp.l` with $90000050) |
| case_negative | `Case -28672` | 1 | ok | ok | ok | `selcasefits` true, `cmp.w` (`selcomw`) |
| case_half | `Case 36864.5` | 2 | ok | 1 | 1 | `selwidecase` Float |
| case_65536 | `Case 65536` (w=0) | 2 | ok | 1 | 1 | `selwidecase` Long |

### `Case` of a Byte `Select` (scratch program, not in the test; r=1 matched, 3 the next Case, 2 Default)

| Case | expected (decision C) | port | 1.95 | 2.10 |
|---|---|---|---|---|
| `Case $90` (a=$90) | 1 | 2 | 1 | 1 |
| `Case 144.0` | 1 | 2 | 1 | 1 |
| `Case $80+$10` | 1 | 2 | 1 | 1 |
| `Case -112` | 1 | 1 | 1 | 1 |
| `Case $FF90` | 2 | 2 | 1 | 1 |
| `Case 144.5` | 2 | 2 | 1 | 1 |
| `Case 200` (b=200) | 1 | 2 | 1 | 1 |
| `Case #kb` (#kb=200) | 1 | 2 | 1 | 1 |
| `Case 255` then `Case -1` (b=-1) | 1 | 3 | 1 | 1 |
| `Case 5` (c=5) | 1 | 1 | 1 | 1 |

### `Case` ranges and lists (scratch programs)

`Case $80 To $90` and `Case 1,$85`: "Garbage at End of Line" in the port,
1.95 and 2.10. `Case` has no range or list form; D7's range question does
not arise.

### Interactions with #978 and Long controls (case word_const_other)

| check | expression | expected | port | 1.95 | 2.10 | code |
|---|---|---|---|---|---|---|
| byte_ff90 | `a=$FF90` (a.b=$90) | 0 | ok | ok | ok | L |
| byte_36864 | `a=36864` (a.b=$90) | 0 | ok | ok | ok | L |
| word_200 | `w=200` (w=200) | -1 | ok | ok | ok | W |
| word_90 | `w=$90` (w=-112) | 0 | ok | ok | ok | W |
| long_hex | `l=$90000000` (l=$90000000) | -1 | ok | ok | ok | `cmp.l #$90000000` |
| long_dec | `l=2415919104` | -1 | ok | ok | ok | `cmp.l #$90000000` |
| long_ne_left | `$90000000<>l` | 0 | ok | ok | ok | `cmp.l` |

## The port's paths against design.md "Context"

- A whole constant without a point (literal, named, fold, also the
  boundaries 32768, $8000, 65535, $FFFF): a Long comparison, the Word
  `ext.l`, the constant `$0000xxxx`, as "Context" says.
- A fold with a point whose value is whole (`36863.5+0.5`, `18432*2.0`):
  a Long comparison like the whole forms (not Float).
- A lone literal with a point (`36864.0`, `3.6864E4`) beyond the Quick
  range: a Float comparison (SPFlt, SPCmp), as "Context" presumed; the
  same for every element form and in `Until`.
- `Case`: as "Context" says for Word (`selwidecase` Long, `cmp.l` against
  `ext.l`); `Case 36864.0` goes the Float way of `selwidecase`. For Byte
  the port's `Case $90` is the Word comparison against `ext.w` (no match),
  as "Context" says; but the originals match (finding 1).

## Open for the coordinator (Decide)

1. The `Case` part: since both originals match a `Case` of 128..255 under
   a Byte `Select` and of 32768..65535 under a Word `Select`, the `Case`
   behaviour of decision C restores the original's behaviour for these
   constants; #1302 and the `Case` cases of #1298 are a port bug brought
   in by #1238's fix, not original bugs. That changes the labels of
   #1302, the test key (`fixed = 1302` for a port bug instead of
   `fixed-orig`; tasks 3.1/3.2 planned the Byte `Case` cases in the
   `fixed-orig = 978` test), the deviations rows (#978's and #1238's), and
   whether the Word `Case` cases belong in the bug-orig test of #1298 (in
   the originals they pass: they cannot be declared as the original's
   deviations of an original bug). Not decided here.
2. The point form beyond the Quick range (D3): the Word/Long comparison
   needs a change of the comparison's type, or the fallback with the
   Float comparison against the exact FFP value of -28672.

The draft test (both files) is in the task branch's worktree, not
committed; with the answers it is cut to the `=`/`<>` cases (and the
`Case` cases moved where the answer puts them) and committed in 1.3.
