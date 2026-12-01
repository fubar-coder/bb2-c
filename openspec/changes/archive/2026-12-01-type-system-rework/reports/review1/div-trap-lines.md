# The division trap on the CD: the changed lines with a non-literal divisor, read one by one

Follow-up of review 1, question F5 (a) (`review1-differences.md`, section 3.6
and F5), decided by the user on 2026-11-30: read the lines and judge per
line whether the divisor can be 0 in practice. State: main at 627991114
(the trap: b75b29694, 5af706d85, task 4.7 of `type-system-rework`).

## Result

117 lines in 36 CD sources (128 value tests) were read.

| Verdict | Lines | Files |
|---|---|---|
| never 0 | 82 | 33 |
| 0 possible only on bad input | 11 | 6 |
| 0 reachable in normal use: on every run | 6 | 5 |
| 0 reachable in normal use: rare, or needs a coincidence | 10 | 5 |
| 0 reachable, but no change: a Float division, the originals trap too | 8 | 2 (one file, twice on the CD) |

**Five CD programs stop in the port's division trap on every run, where
the originals run:**

| Program | Line | What divides by 0 | Originals | Port |
|---|---|---|---|---|
| `BUI5/FADING/AGA_FADE.BB2` | 47 (called from 62) | `For a.q= 1 To 0 Step -1/speed.w`, the first call passes `speed` 0 on purpose ("fade out" at once) | the step is $7FFFFFFF, the loop body runs 0 times, the demo goes on (measured) | Software Failure before the picture is shown (measured) |
| `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2` | 46 | `For i=0 To 1500` / `distance(i)=100/i`, first pass | `distance(0)` = 32767.99998, the demo runs (measured) | Software Failure at start-up (measured) |
| `.../TEDDEMOS/LINE_TORUS2.BB2` | 48 | the same lines | the same | the same |
| `.../TEDDEMOS/LINE_TORUS3.BB2` | 87 | the same lines | the same | the same |
| `BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2` | 230, 234 | `xdelta=xdelta/(b-c)`: left and right x of a scan line are equal at a corner of a triangle | the delta is 32767.99998 and is not used for the one pixel of that line: the picture is right | Software Failure in the first frame (the expression measured; the program read and simulated: 90 % of random triangles have such a line) |

"Measured" is the expression in a small test program (section "The
measurements"), not the CD program itself; none of the CD programs was run.

Five more programs can reach a divisor 0 in normal use, by a coincidence
or a particular input: `DEFENDER.BB2` (1598, 1632), `ABALL2.BB2` (74, 78,
137), `CUBERENDER.BB2` (116), `TEXTVIEW.BB2` (117), `DUAL.BB` (96, 118,
119). Of these `DUAL.BB` 118/119 is the likely one (the mouse pointer
crossing the line through two other points; an estimate, not run). In
every one of the 16 reachable lines the originals went on with
32767.99998 and the program survived it: a wrong value for one frame, one
table cell or one slider, in `ABALL2` even the right limit (`ATan` of
"infinity"). No line was found where the originals' value did visible
harm.

## The list, and how it relates to review 1's "120 lines of 34 files"

Review 1 gave "131 tests on 120 lines of 34 files" as a static upper
bound; the script of that count is not among its data. The list here is
made again from `review1/cd/tag-cd.json` and `tag-clib.json`: every value
test whose tags are not `SAME` in at least one library set and whose
source text has a `/` or `Mod` not followed by a number (`-?[0-9$%.]`):
128 tests on 117 lines of 36 files. The two counts differ by the pattern
for "not a literal" (here `#name` constants count as not literal, as in
review 1, and so do `(`, a function and `-name`). The sources were read
in the detokenised texts of task 8.2 (`wt82/detok/`, line numbers as in
the editor).

**What the list is not:** it holds only lines whose value test differs
between the originals and the port for another reason (range, rounding);
the trap can hit any division on the CD, changed line or not. Divisions
on unchanged lines were not read (for example `ZOMBIES.BB2`:815
`objects(l)\dam/objects(l)\hits`, `STARTREK.BB2`:458-462). The 496
compiling CD sources hold more such lines than these 117.

## What the originals do at a divisor 0

The originals take the routine from the **type so far** at the operator
(`docs/blitz2/expression-types.md`, "The types and the type so far"): it
starts as the destination's type and is raised by every operand of a
higher type (a Quick under a Long is cut instead). So a Word divided by a
Word under a Quick destination is a Quick division, and a Quick operand
under a Word destination makes it a Quick division too (measured, cases
`word_dest`, `narrow_fc`).

| Operation, type so far | Code (blitz2.s 1.95) | At a divisor 0 |
|---|---|---|
| `/` Byte, Word | `dodivb`, `dodivw`, 9472-9482: inline `ext.l` + `DIVS.W` | the CPU's division trap |
| `/` Long | `dodivl`, 9483: ldivlib `longdiv` | $7FFFFFFF, whatever the dividend's sign (also 0/0); no error |
| `/` Quick | `dodivq`, 9485: ldivlib `quickdiv` | $7FFFFFFF = 32767.99998, whatever the sign (measured: `-1/0`, `0/0`, `100/0`) |
| `/` Float | `dodivf`, 9487: mathffp `SPDiv` (-84) | the CPU's division trap (in mathffp) |
| `Mod` Byte, Word | `domodb`, `domodw`, 9448-9452: modlib (`DIVS.W`) | the trap (Word; a Byte `Mod` under a Long destination is a Long `Mod`) |
| `Mod` Long | `domodl`, 9455: modlib `modlong` | the dividend (measured `mod_int`: 5) |
| `Mod` Quick | `domodq`, 9459: modlib `modquick`, "now a word" | the trap (`DIVS.W` on the whole parts) |
| `Mod` Float | `domodf`, 9463: modlib `modfloat`, "now a long" | the dividend |

Sources: `archive/sources/blitz2-1.95/blitz2.s:9448-9488` (the emitters),
the table of handlers per type at 14702-14771; the libraries' values as
recorded in `libs/acidlibs/ldivlib.c:73-78` (the original returned
$7FFFFFFF "for any sign, it tested the divisor before the signs", #200)
and `libs/acidlibs/modlib.c:12-14`; `design.md`, "Findings of task 4.7";
the declared deviations of `tests/blitz2/expr-tsr-div0-trap.test.toml`
(the original goes on in the cases byte, word, long, quick, wide,
whole_quotient_quick, nested_left, nested_right, mod_byte, mod_long: all
under a Long or Quick destination; it stops in float,
whole_quotient_float, mod_word, mod_quick). The originals' library
sources are tokenised (`archive/aminet/amibl2src/bblibsrc/ldivlib`,
`modlib`) and were not read here.

The port (task 4.7): the division trap in every one of these cases
(`divtrap`: `tst.l` / `bne.s` / `divu.w` before `longdiv`, `quickdiv`,
`lqdiv`, `domodlong`, `domodfloat`; the 48.16 routines trap themselves).
So the trap changes the behaviour of a line exactly when the originals'
operation was a Long or Quick `/` or a Long or Float `Mod`. Of the 35
lines whose divisor can be 0 at all, that is the case for 27; the 8
others are Float divisions (`GORNY3DLIB.BB2` / `3DLIB.BB2` 745, 746,
806, 807). Among the 82 "never 0" lines there are Float divisions too
(a Float operand, `Pi`); they were not told apart, the verdict does not
depend on it.

## The measurements

One test program in the BASIC test model, run from a scratch directory
with `corpusrun case --side originals` (blitz2 1.95 with the CD's
libraries) and `--side port` (main at 627991114, the port's libraries),
runtime error checking off, one emulator session at a time:

```
!TestCase{for_step}     sp.w=0 : n.l=0
                        For a.q=1 To 0 Step -1/sp : n+1 : Next
!TestCase{quick_neg}    q.q=-1 : z.q=0 : r.q=q/z      and  r.q=0/z
!TestCase{word_dest}    xs.q=3 : zs.q=425 : x.w=160+(xs ASL 7)/(425-zs)
!TestCase{idx0}         i.q=0 : d.q=100/i
!TestCase{narrow_fc}    fc.q=3 : lr.w=0 : iw.w=0 : t.w=(fc*(lr-iw)+fc*iw)/lr
!TestCase{mod_int}      am.w=0 : t2.w=(Int(Rnd(3)+5) MOD am)
!TestCase{wq_dest}      b.w=0 : c.w=0 : xd.q=5 : xd=xd/(b-c)
```

| Case | The form of | Original 1.95 | Port |
|---|---|---|---|
| `for_step` | AGA_FADE:47 | no trap; n = 0 (the body never runs), a = $00010000 | Software Failure |
| `quick_neg` | - | no trap; $7FFFFFFF for -1/0 and for 0/0 | not run |
| `word_dest` | T-MAPPING:273 | no trap; x = -32609 ($809F) | Software Failure |
| `idx0` | LINE_TORUS1:46 | no trap; $7FFFFFFF | Software Failure |
| `narrow_fc` | GORNY3DLIB:1026 | no trap; t = 32767 | Software Failure |
| `mod_int` | ZOMBIES:703 | no trap; 5, the dividend | Software Failure |
| `wq_dest` | T-MAPPING:230 | no trap; $7FFFFFFF | Software Failure |

2.10 was not run (review 1 found no difference between 1.95 and 2.10 in
4,899 CD value tests).

`T-MAPPING.BB2` 187-240 (the edge buffers and the scan-line loop) was
simulated on the host for 20,000 random triangles: of the about 10,000
drawn ones 90 % have a scan line with `b-c=0` under the port's rounding
(the quotient cut down, a Quick to a Word rounded down), 99 % under the
originals' (towards zero); in both the first drawn triangle has one.

## The lines

Columns: the expression as review 1's test took it, with the types of
its variables; where the divisor comes from (line numbers of the same
file in brackets); the verdict; what the originals returned at 0 and what
the program then did. "Derived" verdicts rest on reading the source only.

### `BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 1596 | `yd=yd/QAbs(xd)` (yd.q xd.q) | computed: `QAbs(xd)`, inside `If QAbs(xd)>QAbs(yd)`, so `QAbs(xd)>0` | **never 0** | - |
| 1598 | `xd=xd/QAbs(yd)` (xd.q yd.q) | computed: `QAbs(yd)` in the `Else` branch (`QAbs(xd)<=QAbs(yd)`): 0 when `xd=0` and `yd=0`, the shooter exactly at the player (`.fire`, 1593) or the baiter exactly on its target point 16 lines above or below the player (`baitercalc`, 1620-1627), in all 32 bits of both Quicks | **reachable: rare or needs a coincidence** | `xd=0/0` is $7FFFFFFF, `yd=Sgn(0)=0`; 1606/1635 `\xs=xd LSL 1+xs` wraps to about `xs`: the bullet or baiter gets the scroll speed and no vertical speed for that frame; the game goes on. Port: Software Failure |
| 1630 | `yd=yd/QAbs(xd)` (yd.q xd.q) | computed: `QAbs(xd)`, inside `If QAbs(xd)>QAbs(yd)`, so `QAbs(xd)>0` | **never 0** | - |
| 1632 | `xd=xd/QAbs(yd)` (xd.q yd.q) | computed: `QAbs(yd)` in the `Else` branch (`QAbs(xd)<=QAbs(yd)`): 0 when `xd=0` and `yd=0`, the shooter exactly at the player (`.fire`, 1593) or the baiter exactly on its target point 16 lines above or below the player (`baitercalc`, 1620-1627), in all 32 bits of both Quicks | **reachable: rare or needs a coincidence** | `xd=0/0` is $7FFFFFFF, `yd=Sgn(0)=0`; 1606/1635 `\xs=xd LSL 1+xs` wraps to about `xs`: the bullet or baiter gets the scroll speed and no vertical speed for that frame; the game goes on. Port: Software Failure |

### `BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 232 | `rrv(l)=(15-rr(l))/speed` (rrv.q rr.q speed.q) | parameter `speed` of `bloodfade{}`; the three calls pass the literals 2, 3, 5 (854, 931, 944) | **never 0** | - |
| 233 | `ggv(l)=(0-gg(l))/speed` (ggv.q gg.q speed.q) | parameter `speed` of `bloodfade{}`; the three calls pass the literals 2, 3, 5 (854, 931, 944) | **never 0** | - |
| 234 | `bbv(l)=(0-bb(l))/speed` (bbv.q bb.q speed.q) | parameter `speed` of `bloodfade{}`; the three calls pass the literals 2, 3, 5 (854, 931, 944) | **never 0** | - |
| 703 | `objects(l)\typ=(Int(Rnd(level+1)) MOD ammunition)` (objects\typ.w Rnd.q ammunition.w) | constant chain: `ammunition.w=4` (38), never written again. (A Long `Mod` in the originals: `Int()` raises the type so far to Long; measured `mod_int`: the dividend, no trap) | **never 0** | - |
| 953 | `accuracy.q=Int((hit/fired)*100)` (accuracy.q hit.q fired.q) | counter `fired` (582, +1 per shot). `.FINISHLEVEL` is reached only with `zkilled>=(level+3)*3` (456); a kill needs damage, damage a hit, a hit a shot (582-627, 815-823): `fired>=1`. Derived from the source, not run | **never 0** | - |

### `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 138 | `n/(z LSR 2+1)` (->q n.q z.q) | computed: `z LSR 2+1` is `(z LSR 2)+1` (shift precedence 6000 over `+` 3000, blitz2.s:14700-14750), `z` 0..32: 1..9 | **never 0** | - |
| 831 | `k2=zconv{k,z}/k` (k2.q zconv.q k.q) | data file: `k=ShapeWidth(64)` (829) of the shape loaded from `asteroids.3dshapes` / `starship.iff` (812, 815); 0 only without the shape | **0 only on bad input** | quickdiv: $7FFFFFFF (32767.99998); `Scale` by a huge factor |

### `BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 131 | `speedx.q(a) - (speedx.q(a)/QAbs(speedx.q(a)))` (speedx.q) | computed: `QAbs(speedx(a))`, guarded by `If speedx.q(a) <> 0` on the same line | **never 0** | - |
| 132 | `speedy.q(a) - (speedy.q(a)/QAbs(speedy.q(a)))` (speedy.q) | computed: `QAbs(speedx(a))`, guarded by `If speedx.q(a) <> 0` on the same line | **never 0** | - |
| 202 | `posx.q(2) + posx.q(2)/QAbs(posx.q(2)) * 30` (posx.q) | constant chain: `posx.q(2)` is set to 22/30 (195, 198) or 297/285 (211, 214) just before | **never 0** | - |
| 218 | `posx.q(2) - posx.q(2)/QAbs(posx.q(2)) * 30` (posx.q) | constant chain: `posx.q(2)` is set to 22/30 (195, 198) or 297/285 (211, 214) just before | **never 0** | - |

### `BSS3/REDMAPEDITOR/EXAMPLES/EXAMPLE_MAP/EXAMPLE.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 27 | `bitm_bwidth=(Peek.w(bitmaddr)ASL 3)/#blockwidth` (bitm_bwidth.q Peekw.w) | constant `#blockwidth=16` (14) | **never 0** | - |

### `BUI5/FADING/AGA_FADE.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 35 | `1/speed.w` (a.q speed.w) | parameter `speed.w` of `AGA_FADE_IN{}`; the only call passes 200 (66) | **never 0** | - |
| 47 | `-1/speed.w` (a.q speed.w) | parameter `speed.w` of `AGA_FADE_OUT{}`: **the program's first call passes the literal 0**, `AGA_FADE_OUT{0,0,1,0,0}` (62, "before we display the picture we fade the palette out"); the second call passes 400 (70) | **reachable: every run** | `Step -1/0` is $7FFFFFFF (positive, whatever the dividend's sign); `For a.q=1 To 0` with that step runs its body 0 times (measured `for_step`: n=0, a=1.0): the call does nothing and the demo goes on to `CreateDisplay` and the fade in. Port: Software Failure at line 62, before the picture is shown (measured `for_step`, port) |

### `BUI7/MARBLES/SOURCE/ABALL2.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 74 | `income=ATan(yforce/xforce)` (income.q yforce.q xforce.q) | computed: `xforce` (Quick). The loop runs `While xforce<>0` (47), but inside one pass `xforce` is rewritten before the divisions: `xforce=-xforce*.8` at a wall (63, 64; 0 when `xforce` is 1/65536) and `xforce=Cos(...)*(s*total)` (77; 0 for a bounce straight up). 137 `.detan` runs every frame after 63/64; 74 and 78 only on a bounce off the hill | **reachable: rare or needs a coincidence** | `yforce/0` is 32767.99998: `ATan` of it is about Pi/2, the right limit (74, 78; `outcome` of 78 is not used); 137 `vec>=500`, so no `rbnd` update. The ball goes on. Port: Software Failure |
| 78 | `outcome=ATan(yforce/xforce)` (outcome.q yforce.q xforce.q) | computed: `xforce` (Quick). The loop runs `While xforce<>0` (47), but inside one pass `xforce` is rewritten before the divisions: `xforce=-xforce*.8` at a wall (63, 64; 0 when `xforce` is 1/65536) and `xforce=Cos(...)*(s*total)` (77; 0 for a bounce straight up). 137 `.detan` runs every frame after 63/64; 74 and 78 only on a bounce off the hill | **reachable: rare or needs a coincidence** | `yforce/0` is 32767.99998: `ATan` of it is about Pi/2, the right limit (74, 78; `outcome` of 78 is not used); 137 `vec>=500`, so no `rbnd` update. The ball goes on. Port: Software Failure |
| 137 | `vec=Abs(yforce/xforce)` (vec.q yforce.q xforce.q) | computed: `xforce` (Quick). The loop runs `While xforce<>0` (47), but inside one pass `xforce` is rewritten before the divisions: `xforce=-xforce*.8` at a wall (63, 64; 0 when `xforce` is 1/65536) and `xforce=Cos(...)*(s*total)` (77; 0 for a bounce straight up). 137 `.detan` runs every frame after 63/64; 74 and 78 only on a bounce off the hill | **reachable: rare or needs a coincidence** | `yforce/0` is 32767.99998: `ATan` of it is about Pi/2, the right limit (74, 78; `outcome` of 78 is not used); 137 `vec>=500`, so no `rbnd` update. The ball goes on. Port: Software Failure |

### `BUI7/MARBLES/SOURCE/CATHWHEEL.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 19 | `acoz(n)=(ACos (n/100)/(2*Pi))*360` (acoz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 24 | `azin(n)=(ASin (n/100)/(2*Pi))*360` (azin.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 32 | `sataz(n)=(ATan(n/100)/(2*Pi))*360` (sataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 33 | `mataz(n)=(ATan(n/10)/(2*Pi))*360` (mataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 34 | `lataz(n)=(ATan(n)/(2*Pi))*360` (lataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |

### `BUI7/MARBLES/SOURCE/CHECKS.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 4 | `z(n)=320/float` (z.q float.f) | loop variable: `For float.f=2 To 32 Step 0.05` | **never 0** | - |

### `BUI7/MARBLES/SOURCE/CUBERENDER.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 116 | `temp=320/(320-(\zt+obj(ob)\z))` (temp.q \zt.q obj\z.q) | computed and user input: `320-(\zt+obj(ob)\z)`; `obj(0)\z` moves with the joystick (70, `+Joyy(1)` per frame), `\zt` is the rotated z of a corner (111). 0 when a corner lies exactly in the eye plane (z=320, all 32 bits) while the user pushes the object through it. The guard of 115 (`If \zt=0`) tests the wrong value | **reachable: rare or needs a coincidence** | quickdiv: $7FFFFFFF (32767.99998) as `temp`: that corner is drawn far off for one frame. Port: Software Failure |

### `BUI7/MARBLES/SOURCE/RCANDLE.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 19 | `acoz(n)=(ACos (n/100)/(2*Pi))*360` (acoz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 24 | `azin(n)=(ASin (n/100)/(2*Pi))*360` (azin.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 32 | `sataz(n)=(ATan(n/100)/(2*Pi))*360` (sataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 33 | `mataz(n)=(ATan(n/10)/(2*Pi))*360` (mataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |
| 34 | `lataz(n)=(ATan(n)/(2*Pi))*360` (lataz.q n.q) | constant: `(2*Pi)` | **never 0** | - |

### `BUI7/MARBLES/SOURCE/SCROLL.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 301 | `sh=((eh/(2*Pi))*35)+1` (sh.q eh.q) | constant: `(2*Pi)` | **never 0** | - |

### `BUI7/MARBLES/SOURCE/TOWERGEN.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 55 | `cavg=cadd/pos(i)` (cavg.q cadd.q pos.w) | computed table: `pos(i)` (Word, 32) counts the entries of `cir()` equal to `i`, 0..100. `cir(n)=Int(radi-Cos(i)*radi)` (22) rises by at most radi*unit = 0.9875 per step, so no whole number 0..100 is left out and every `pos(i)>=1`. No input. Derived from the source, not run | **never 0** | - |

### `BUM10A/BUM10EXAMPLES2/TEDSDEMOS/LINE_TORUS6.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 234 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |

### `BUM10A/BUM10EXAMPLES2/USERCODE2/CHECKERSCAPE.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 76 | `xt=x1/z+165` (xt.q x1.q z.w) | loop-computed: `z=500` then `z=z-30` for 11 passes (62-64): 470..170 | **never 0** | - |
| 77 | `yt=y1/(z)+125` (yt.q y1.q z.w) | loop-computed: `z=500` then `z=z-30` for 11 passes (62-64): 470..170 | **never 0** | - |

### `BUM10A/BUM10EXAMPLES2/USERCODE2/FUN_VECTORS.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 90 | `r.q=1/vector_magnitude{*v}` (r.q vector_magnitude.q) | function value: `vector_magnitude{*v}`, 0 for a zero vector (or one shorter than 1/256). An include file; no call of `unit_vector{}` in the 214 detokenised CD sources | **0 only on bad input** | quickdiv: $7FFFFFFF (32767.99998) as `r`: the vector is scaled to nonsense |
| 154 | `dot_product{*N,*L}/rhs` (->q dot_product.q rhs.q) | computed: `rhs`, guarded by `If rhs=0 Then rhs=0.0001` (153) | **never 0** | - |

### `BUM10A/BUM10EXAMPLES2/USERCODE2/T-MAPPING.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 191 | `xdelta=b/Abs(a)` (xdelta.q b.w a.w) | computed: `Abs(a)`, guarded by `If a<>0` on the same line | **never 0** | - |
| 198 | `xdeltal=b/Abs(a)` (xdeltal.q b.w a.w) | computed: `Abs(a)`, guarded by `If a<>0` on the same line | **never 0** | - |
| 212 | `xdelta=b/Abs(a)` (xdelta.q b.w a.w) | computed: `Abs(a)`, guarded by `If a<>0` on the same line | **never 0** | - |
| 230 | `xdelta=xdelta/(b-c)` (xdelta.q b.w c.w) | computed: `b-c`, the left and right x of a scan line read from the edge buffers (227-228). **At a corner of every triangle both edges hold the same x** (`.storetriangle`, 187-220, writes each edge from its first corner on, 203; the edges 2-1 and 1-3 meet at y(1), 2-3 and 1-3 at y(3); read back at 227-228), so `b-c=0` on the first or last scan line whenever the stepped edge ends exactly on the corner; no guard. A simulation of 187-240 on 10,000 random triangles with the rounding of the port: 90 % have such a scan line, the first drawn triangle already (with the rounding of the originals 99 %) | **reachable: every run** | `xdelta`/`ydelta` become 32767.99998 (measured `wq_dest`: $7FFFFFFF); the inner loop `For d=c To b` then draws the one pixel of that line and the huge delta is not used again: the picture is right. Port: Software Failure in the first frame (measured `wq_dest`, port). By reading and simulation; the program itself was not run |
| 234 | `ydelta=ydelta/(b-c)` (ydelta.q b.w c.w) | computed: `b-c`, the left and right x of a scan line read from the edge buffers (227-228). **At a corner of every triangle both edges hold the same x** (`.storetriangle`, 187-220, writes each edge from its first corner on, 203; the edges 2-1 and 1-3 meet at y(1), 2-3 and 1-3 at y(3); read back at 227-228), so `b-c=0` on the first or last scan line whenever the stepped edge ends exactly on the corner; no guard. A simulation of 187-240 on 10,000 random triangles with the rounding of the port: 90 % have such a scan line, the first drawn triangle already (with the rounding of the originals 99 %) | **reachable: every run** | `xdelta`/`ydelta` become 32767.99998 (measured `wq_dest`: $7FFFFFFF); the inner loop `For d=c To b` then draws the one pixel of that line and the huge delta is not used again: the picture is right. Port: Software Failure in the first frame (measured `wq_dest`, port). By reading and simulation; the program itself was not run |
| 273 | `x=160+(xs ASL 7)/(425-zs)` (x.w xs.q zs.q) | computed from the object data in the source: `425-zs`, `zs` the rotated z of an object point (268). 0 only for a point exactly in the eye plane (z=425.0); the shipped objects are far smaller | **0 only on bad input** | Quick division under the Word destination (measured `word_dest`): 160+32767.99998 wraps, the point lands off screen. Port: Software Failure (measured) |
| 274 | `y=64+(y1 ASL 6)/(425-zs)` (y.w y1.q zs.q) | computed from the object data in the source: `425-zs`, `zs` the rotated z of an object point (268). 0 only for a point exactly in the eye plane (z=425.0); the shipped objects are far smaller | **0 only on bad input** | Quick division under the Word destination (measured `word_dest`): 160+32767.99998 wraps, the point lands off screen. Port: Software Failure (measured) |

### `BUM9A/BUM9EXAMPLES2/GORNY_3D/GORNY3DLIB.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 745 | `dx_left = (x3-x1)/height` (dx_left.f x3.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 746 | `dx_right = (x3-x2)/height` (dx_right.f x3.l x2.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 806 | `dx_left = (x2-x1)/height` (dx_left.f x2.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 807 | `dx_right= (x3-x1)/height` (dx_right.f x3.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 1026 | `temp_red(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_red.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1031 | `temp_green(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_green.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1036 | `temp_blue(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_blue.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1652 | `x1=(HALF_SCREEN_WIDTH+x1*VIEWING_DISTANCE/z1)` (x1.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z1.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1653 | `y1=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y1*VIEWING_DISTANCE/z1)` (y1.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z1.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1655 | `x2=(HALF_SCREEN_WIDTH+x2*VIEWING_DISTANCE/z2)` (x2.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z2.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1656 | `y2=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y2*VIEWING_DISTANCE/z2)` (y2.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z2.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1658 | `x3=(HALF_SCREEN_WIDTH+x3*VIEWING_DISTANCE/z3)` (x3.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z3.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1659 | `y3=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y3*VIEWING_DISTANCE/z3)` (y3.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z3.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1670 | `x4=(HALF_SCREEN_WIDTH+x4*VIEWING_DISTANCE/z4)` (x4.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z4.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1671 | `y4=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y4*VIEWING_DISTANCE/z4)` (y4.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z4.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |

### `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_VECTORS.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 90 | `r.q=1/vector_magnitude{*v}` (r.q vector_magnitude.q) | function value: `vector_magnitude{*v}`, 0 for a zero vector (or one shorter than 1/256). An include file; no call of `unit_vector{}` in the 214 detokenised CD sources | **0 only on bad input** | quickdiv: $7FFFFFFF (32767.99998) as `r`: the vector is scaled to nonsense |
| 154 | `dot_product{*N,*L}/rhs` (->q dot_product.q rhs.q) | computed: `rhs`, guarded by `If rhs=0 Then rhs=0.0001` (153) | **never 0** | - |

### `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS1.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 31 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |
| 46 | `distance(i)=100/i` (distance.q i.q) | loop variable: `For i=0 To 1500` / `distance(i)=100/i`: **the first pass divides by `i=0`**, at start-up, on every run | **reachable: every run** | `distance(0)` becomes 32767.99998 (measured `idx0`: $7FFFFFFF) and the table is built; the demo runs. Port: Software Failure while the table is built, before anything is drawn (measured `idx0`, port) |

### `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS2.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 33 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |
| 48 | `distance(i)=100/i` (distance.q i.q) | loop variable: `For i=0 To 1500` / `distance(i)=100/i`: **the first pass divides by `i=0`**, at start-up, on every run | **reachable: every run** | `distance(0)` becomes 32767.99998 (measured `idx0`: $7FFFFFFF) and the table is built; the demo runs. Port: Software Failure while the table is built, before anything is drawn (measured `idx0`, port) |

### `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS3.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 42 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |
| 87 | `distance(i)=100/i` (distance.q i.q) | loop variable: `For i=0 To 1500` / `distance(i)=100/i`: **the first pass divides by `i=0`**, at start-up, on every run | **reachable: every run** | `distance(0)` becomes 32767.99998 (measured `idx0`: $7FFFFFFF) and the table is built; the demo runs. Port: Software Failure while the table is built, before anything is drawn (measured `idx0`, port) |

### `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS4.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 44 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |

### `BUM9B/BUM9EXAMPLES1/TEDDEMOS/LINE_TORUS5.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 39 | `ang1=(2*Pi)*(#sc1/#num)` (ang1.q) | constant `#num=200` | **never 0** | - |

### `BUM9B/BUM9EXAMPLES1/USERCODE/BEZIER1.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 40 | `XS1=X1-((X1-XC)*STE)/S` (XS1.q X1.q XC.q STE.q S.q)<br>`YS1=Y1-((Y1-YC)*STE)/S` (YS1.q Y1.q YC.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |
| 41 | `XS2=XC-((XC-X2)*STE)/S` (XS2.q XC.q X2.q STE.q S.q)<br>`YS2=YC-((YC-Y2)*STE)/S` (YS2.q YC.q Y2.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |
| 42 | `XS=XS1-((XS1-XS2)*STE)/S` (XS.q XS1.q XS2.q STE.q S.q)<br>`YS=YS1-((YS1-YS2)*STE)/S` (YS.q YS1.q YS2.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |
| 62 | `XS1=X1-((X1-XC)*STE)/S` (XS1.q X1.q XC.q STE.q S.q)<br>`YS1=Y1-((Y1-YC)*STE)/S` (YS1.q Y1.q YC.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |
| 63 | `XS2=XC-((XC-X2)*STE)/S` (XS2.q XC.q X2.q STE.q S.q)<br>`YS2=YC-((YC-Y2)*STE)/S` (YS2.q YC.q Y2.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |
| 64 | `XS=XS1-((XS1-XS2)*STE)/S` (XS.q XS1.q XS2.q STE.q S.q)<br>`YS=YS1-((YS1-YS2)*STE)/S` (YS.q YS1.q YS2.q STE.q S.q) | constant chain: `S=9` (18, 105), never anything else | **never 0** | - |

### `BUM9B/BUM9EXAMPLES1/USERCODE/SPHERE.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 66 | `r.q=1/vector_magnitude{*v}` (r.q vector_magnitude.q) | not executed: every call of `unit_vector{}` is commented out (269-284). (As code: `vector_magnitude{*v}`, 0 for a zero vector) | **never 0** | - |
| 76 | `lhs/rhs` (->q lhs.q rhs.q) | computed: `rhs`, guarded by `If rhs=0 Then rhs=0.0001` (74) | **never 0** | - |

### `EXAMPLES/AMIGAMODE/BIO.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 43 | `tot.l=(fdate-birth+x) MOD dcycle` (tot.l fdate.l birth.l x.q dcycle.q) | constant chain: `dcycle` is 23, 28 or 33 (`Select i`, 37-41) | **never 0** | - |
| 45 | `y=Sin((tot+f)*2*Pi/dcycle)*33` (y.q tot.l f.q dcycle.q) | constant chain: `dcycle` is 23, 28 or 33 (`Select i`, 37-41) | **never 0** | - |

### `EXAMPLES/AMIGAMODE/TEXTVIEW.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 43 | `bod=vl/l` (bod.q vl.q l.q) | data file: `l`, the number of lines read; guarded by `If l>vl` on the same line (and `If l=0 Then End`, 31) | **never 0** | - |
| 117 | `(cl-1)/(l-vl)` (->q cl.q l.q vl.q) | data file and screen: `l-vl`, the lines of the text minus the visible lines (`vl=Int((DispHeight-40)/8)`, 13). 0 for a text of exactly `vl` lines; `showprop` then runs when a topic gadget is clicked (97) or the up arrow is used with `cl>1` (63-69). A valid input, but one particular length | **reachable: rare or needs a coincidence** | the pot value of `SetVProp` is 32767.99998 (out of 0..1): the slider is set wrong; the viewer goes on. Port: Software Failure |

### `EXAMPLES/ANDREWSDEMOS/3DLAND.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 17 | `rr=150*16/(cnt)` (rr.q cnt.w) | loop variable `cnt.w`, guarded by `If cnt>1` (16) | **never 0** | - |
| 20 | `c=1/c` (c.q) | constant chain: `c=2*Pi/512` (11), about 0.0123 | **never 0** | - |
| 53 | `ang1=2*Pi/#size*ii` (ang1.q ii.w) | constant `#size=8` | **never 0** | - |
| 57 | `ang2=2*Pi/#size*jj` (ang2.q jj.w) | constant `#size=8` | **never 0** | - |

### `EXAMPLES/ANDREWSDEMOS/ART5.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 32 | `tx=(cnta/#size)*4-2` (tx.q cnta.q) | constant `#size=15` | **never 0** | - |
| 33 | `ty=(cntb/#size)*4-2` (ty.q cntb.q) | constant `#size=15` | **never 0** | - |
| 103 | `fac=1/(dist+0.1)` (fac.q dist.q) | computed: `dist+0.1` with `dist=dx*dx+dy*dy>=0` (101; `dx`, `dy` within +-16) | **never 0** | - |
| 107 | `tz=tz/tot` (tz.q tot.q) | computed: `tot`, the sum of six `fac=1/(dist+0.1)`, each above 0.002 | **never 0** | - |
| 113 | `fac=1/(ry+4)` (fac.q ry.q) | computed: `ry+4`, `ry=ty*0.866-0.5*tz` with `ty` in -2..2 and `tz` in -1..1 (a weighted mean of `(Rnd-0.5)*2`, 48): above 1.7 | **never 0** | - |

### `EXAMPLES/ANDREWSDEMOS/DUAL.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 96 | `*l\delx=dx/dist,dy/dist` (*l\delx.q dx.q dist.q dy.q) | computed and user input: `dist=Sqr(dx*dx+dy*dy)` between two points, one of them the mouse pointer (47). 0 only when the pointer is within 1/256 pixel of a random point in x and y (the points have fractions, `Rnd*100`, 58) | **reachable: rare or needs a coincidence** | `delx`, `dely` become 32767.99998: wrong lines for that frame. Port: Software Failure |
| 118 | `u=(dx**g\dely-dy**g\delx)/det` (u.q dx.q *g\dely.q dy.q *g\delx.q det.q) | computed and user input: `det`, the cross product of the directions of two bisectors that share a point (116); 0 when the three points lie on one line to within 1/65536. One of the points follows the mouse (47), `.Draw` runs every frame: while the pointer moves it crosses the line through two other points again and again, and on some pixels `det` is exactly 0. Estimate (not run): of the order of one pointer position in a thousand, so likely within a minute of moving the mouse | **reachable: rare or needs a coincidence** | `u`, `v` become 32767.99998 and clip one line wrongly for that frame (137-159); the demo goes on. Port: Software Failure |
| 119 | `v=(dx**h\dely-dy**h\delx)/det` (v.q dx.q *h\dely.q dy.q *h\delx.q det.q) | computed and user input: `det`, the cross product of the directions of two bisectors that share a point (116); 0 when the three points lie on one line to within 1/65536. One of the points follows the mouse (47), `.Draw` runs every frame: while the pointer moves it crosses the line through two other points again and again, and on some pixels `det` is exactly 0. Estimate (not run): of the order of one pointer position in a thousand, so likely within a minute of moving the mouse | **reachable: rare or needs a coincidence** | `u`, `v` become 32767.99998 and clip one line wrongly for that frame (137-159); the demo goes on. Port: Software Failure |

### `EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 434 | `mx=Int((mx-24)/(cw*8))` (mx.q cw.q) | constant chain: `cw=12` (526, `.defaults`), never written again | **never 0** | - |

### `EXAMPLES/SIMONSDEMOS/EDIT.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 67 | `posy/height` (->q posy.q height.q)<br>`wh/height` (->q wh.q height.q) | constant chain: `width=128`, `height=64` (5, 6), never written again | **never 0** | - |
| 68 | `posx/width` (->q posx.q width.q)<br>`ww/width` (->q ww.q width.q) | constant chain: `width=128`, `height=64` (5, 6), never written again | **never 0** | - |

### `EXAMPLES/TOOLS/INTUITOOLS2.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 264 | `\x=Int((\x+gx/2)/gx)*gx` (\x.w gx.q)<br>`\w=Int((\w+gx/2)/gx)*gx` (\w.w gx.q) | variable `gx`/`gy` (1 or 8, 110, 131), guarded by `If gx Then` / `If gy Then` on the same line | **never 0** | - |
| 265 | `\y=Int((\y+gy/2)/gy)*gy` (\y.w gy.q)<br>`\h=Int((\h+gy/2)/gy)*gy` (\h.w gy.q) | variable `gx`/`gy` (1 or 8, 110, 131), guarded by `If gx Then` / `If gy Then` on the same line | **never 0** | - |

### `EXAMPLES/TOOLS/SHAPEGRABBER.BB`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 121 | `tx=Int((xp-xo)/gx)` (tx.q xp.q xo.q gx.q)<br>`ty=Int((yp-yo)/gy)` (ty.q yp.q yo.q gy.q) | user input, clamped: `gx`, `gy` start at 8 (5); the grid tool sets them from the mouse and clamps them to >=1 (176-178) | **never 0** | - |

### `INTERNET/GORNY/3DLIB.BB2`

| Line | Expression (types) | The divisor | Verdict | The originals at 0, and then |
|---|---|---|---|---|
| 745 | `dx_left = (x3-x1)/height` (dx_left.f x3.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 746 | `dx_right = (x3-x2)/height` (dx_right.f x3.l x2.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 806 | `dx_left = (x2-x1)/height` (dx_left.f x2.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 807 | `dx_right= (x3-x1)/height` (dx_right.f x3.l x1.l height.f) | computed: `height=y3-y1` (Float, 743 / 805), 0 for a triangle with all three corners on one line (`DrawTriangle2D`, 912-921 calls with `y1=y2`, `y3` not tested) | **no change: the original trapped too** | a Float division (the destination is a Float): mathffp `SPDiv` traps in the originals too (expr-tsr-div0-trap, cases `float`, `whole_quotient_float`). No change |
| 1026 | `temp_red(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_red.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1031 | `temp_green(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_green.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1036 | `temp_blue(i-fr)=(fc*(lr-i)+lc*i)/lr` (temp_blue.w fc.q lr.w i.w lc.q) | parameter `lr.w` of `TouchPalette{}` (the last colour register); the callers pass 15 or 31 (G3D_DEMO1:25, G3D_DEMO2:58, 62, G3D_DEMO3:74). 0 only for a palette range ending at register 0 | **0 only on bad input** | a Quick division (`fc` is a Quick; measured `narrow_fc`: 32767 in the Word, no trap): a wrong colour value. Port: Software Failure (measured) |
| 1652 | `x1=(HALF_SCREEN_WIDTH+x1*VIEWING_DISTANCE/z1)` (x1.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z1.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1653 | `y1=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y1*VIEWING_DISTANCE/z1)` (y1.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z1.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1655 | `x2=(HALF_SCREEN_WIDTH+x2*VIEWING_DISTANCE/z2)` (x2.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z2.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1656 | `y2=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y2*VIEWING_DISTANCE/z2)` (y2.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z2.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1658 | `x3=(HALF_SCREEN_WIDTH+x3*VIEWING_DISTANCE/z3)` (x3.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z3.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1659 | `y3=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y3*VIEWING_DISTANCE/z3)` (y3.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z3.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1670 | `x4=(HALF_SCREEN_WIDTH+x4*VIEWING_DISTANCE/z4)` (x4.l HALF_SCREEN_WIDTH.l VIEWING_DISTANCE.l z4.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |
| 1671 | `y4=(HALF_SCREEN_HEIGHT-ASPECT_RATIO*y4*VIEWING_DISTANCE/z4)` (y4.l HALF_SCREEN_HEIGHT.l ASPECT_RATIO.f VIEWING_DISTANCE.l z4.l) | computed: `z1`..`z4`, guarded by `If z1=0 Then z1=1` (1648-1650, 1669) | **never 0** | - |

## Open points

* The 16 reachable lines and the 11 "bad input" lines are all Quick
  divisions in the originals (8 of the 11 under a Word destination:
  `T-MAPPING.BB2` 273, 274, the `TouchPalette` lines). No Long `/` and
  no Long or Float `Mod` with a reachable 0 was found in this list.
* Not run: the ten CD programs named above as a whole (they need their
  data files, a display, and for `DUAL.BB`, `CUBERENDER.BB2` and
  `TEXTVIEW.BB2` input). The five "every run" verdicts rest on the
  measured expression plus the reading of the path to it (for
  `T-MAPPING.BB2` plus the simulation).
* The estimates for the "rare" lines (`DUAL.BB`, `DEFENDER.BB2`,
  `ABALL2.BB2`, `CUBERENDER.BB2`) are guesses from the arithmetic, not
  measurements.
* Divisions on lines outside review 1's "changed" set were not read (see
  above).

Supporting data: `reports/review1/div-trap/ (the test and the list; logs and the simulation script stayed local in ~/.local/share/bb2-c-work/review1/div-trap/)` (the test `divz.test.bas`/`.toml`, the logs `run2.log` originals and `run3.log` port, the simulation `tmap.py`, the list `list.txt`).
