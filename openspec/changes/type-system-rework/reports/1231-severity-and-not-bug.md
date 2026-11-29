# type-system-rework: the severity of #1231 and the NOT port bug

Analysis of 2026-11-29 against main 65ff7647c; the pushed state is
f7659772d. Compilers built in scratch worktrees (removed again):
`pre` = ddb0260f2 (= 0a8fe5db6^), `post` = 0a8fe5db6, `pushed` =
f7659772d, b5aeeb62c and b5aeeb62c^. Emulator runs with `corpusrun cd`
and `corpusrun case`; the logs are in
`~/.local/share/bb2-c-work/wt1231/` (`cd1/`, `fcd/`, `c1/`, `c2/`; local,
disposable).

## Check 1: the severity of #1231

**Verdict: no CD source is affected by #1231. By the rule of 2026-11-29
(affected example program -> 1, none -> 5) the row of #1231 is level 5.**

None of the code changes of 0a8fe5db6 in the 11 sources is #1231's. They
are the other part of 3.3 (a constant with a point read by its class
beside a variable). Three of the sources compute other values through
that part; see "Not #1231's, but changed values" - the coordinator
decides where those belong.

### Method

1. The 11 sources compiled from the CD with `pre` and `post` (CD
   libraries, as corpus_cd does): all 11 differ, sizes as in the table.
2. Every numeric literal with a point in the 11 sources and in the
   include `NIGEL_3D/FUN_MATRIX.BB2`: listed from the detokenised texts.
   The only literals with a point and no fraction are `180.0` in
   WBSNAKE.BB2:45, 46 and FUN_MATRIX.BB2:201 (and `1.0` inside a string,
   QUIKASM.BB2:3396). None stands in an expression of constants only.
3. Variants of each source, tokenised with `tedsrc tok` (the round trip
   detok/tok of the unchanged text is byte-identical for all 11) and
   compiled with `pre` and `post`, compared by `sha256_masked`:
   - all literals with a point replaced by `1`: the executables of `pre`
     and `post` are the same for all 11. So every code change of 3.3 in
     these sources is in a line with such a literal.
   - only one line (or one group of equal lines) keeps its literals: the
     executables differ for exactly the lines of the table below.
4. The changed expressions as value tests (`corpusrun case`, CD
   libraries) with `pre`, `post`, blitz2 1.95, and for the changed values
   also with the pushed state and main.

### The changed expressions

| Source:line | Expression | Types | exe size pre -> post | #1231's? | Value |
|---|---|---|---|---|---|
| BUI7/MARBLES/SOURCE/CHECKS.BB2:40 | `j=j+(Joyx(1)*0.07)` | j Quick, Joyx Word | 37428 -> 37472 | no (0.07 has a fraction; a variable operand) | **changes**: with the factor -1 one step is -4587/65536 before, -4588/65536 after (100 steps: -458700 -> -458800); +1 and 0 the same (4587, 0) |
| NIGEL_3D/FUN_EXAMPLE4AGA.BB2:92, FUN_EXAMPLE6AGA.BB2:92, FUN_EXAMPLE7AGA.BB2:108 | `VTemp1\x=1,0.25,1,1` | Word fields | -4 bytes each | no (a constant alone under a Word destination; has a fraction) | same: 1,0,1,1 |
| NIGEL_3D/FUN_EXAMPLE6.BB2:100 | `VTemp1\x=1,0.25,0.5,1` | Word fields | 43672 -> 43668 | no | same: 1,0,0,1 |
| NIGEL_3D/FUN_EXAMPLE4.BB2:96 | `VTemp1\x=1,0,0.5,1` | Word fields | 57008 -> 57004 | no | same: 1,0,0,1 |
| TEDDEMOS/LINE_TORUS4.BB2:82, 83 | `torus()\u[c]=(x*.. + y*.. + z*..)*0.55+120` (83: `+128`) | operands Quick, destination Word | 33512 -> 33428 | no (0.55 has a fraction; variables) | **changes**: e.g. the sum -235.21875: -9 before, -10 after. blitz2 1.95 gives -10; the pushed state gives -9. A sweep of 835 values: sum 99765 before, 99651 after and in 1.95 |
| TEDDEMOS/LINE_TORUS5.BB2:77, 78 | the same with `*0.522+120` | as above | 37968 -> 37884 | no | changes like LINE_TORUS4 (weighted sum of 10098 values 4225224 -> 4224810) |
| USERGAME/WBSNAKE/WBSNAKE.BB2:45, 46 | `x1.f=x+Cos((a1/180.0)*Pi)*r`, `y1.f=y-Sin((a1/180.0)*Pi)*r` | a1 Word; x, y, r Float | 51248 -> 51444 | no: the literal has no fraction, but a1 is a variable and the quotient was a Float before, not whole | **changes** for `scirc{12,4,1,60,300,1}` (line 177, a1=60): x1 $C8000044 (12.5) -> $C8003A44, y1 $C8930A42 -> $C8939042; the pixel at scale 1 is the same (109, 33). The other angles of the program (-90, 0, 180, 45, -180) give the same bits |
| MARKSDEMOS/QUIKASM/QUIKASM.BB2:257, 285 | `y=Int(vl(cw)*.75)` | vl Word array, y Quick | 220956 -> 222632 (with 3079) | no | same for vl 0 to 64 and -25 |
| QUIKASM.BB2:3079 | `vl(wo+1)=(windhp LSR 3+1.5)-wt(wo+1)` | windhp Long, wt Quick, vl Word | | no | same for windhp 256 and 200, wt 0 to 31 |
| INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB:1581 | `cprotect=swordhit*.75` | both Byte | 103600 -> 103596 | no | same for swordhit 5 to 34 |

Lines with a literal with a point whose code did not change: CHECKS:3,
36; FUN_EXAMPLE*: `sby.q=1.5`, `sdelta.q=0.03`, `sby<=0.5`;
FUN_MATRIX.BB2:201 `thi.f=theta*(Pi/180.0)` (the other `180.0`; the same
executable with and without it); FUN_VECTORS.BB2:153; WBSNAKE:164-289
(the 84 `sline`/`scirc` calls); QUIKASM:966, 1307, 3133;
EXPLORER1.4:1423, 1466, 1467, 1540, 1565 (`*.8`), 1918.

### Not #1231's, but changed values (for the coordinator)

Measured with `pre`, `post`, blitz2 1.95, the pushed state f7659772d and
main 65ff7647c (port compilers with the CD's libraries):

| Expression | 1.95 | pushed | pre | post | main |
|---|---|---|---|---|---|
| `j=0 : w.w=-1 : j=j+(w*0.07)`, bits of j | -4587 | -4587 | -4587 | -4588 | -4588 |
| `a1.w=60 : t.f=(a1/180.0)*r` with `r.f=1`, bits | $AAAAAB3F | $AAAAAB3F | $AAAAAB3F | $AAA8003F | $AAA8003F |
| `x1.f=wx+Cos((a1/180.0)*Pi)*r` with a1=60, wx=12, r=1 | $C8000044 | $C8000044 | $C8000044 | $C8003A44 | $C8003A44 |
| `t.f=a1/180.0` (at the root), a1=60 | $AAAAAB3F | | $AAAAAB3F | $AAAAAB3F | |
| `u.w=qs*0.55+120` with `qs=-235.21875` | -10 | -9 | -9 | -10 | -10 |

* CHECKS:40 and WBSNAKE:45/46 leave the original's value with 3.3. In
  WBSNAKE the quotient `a1/180.0` is a Quick-class division cut to 16.16
  (0.33332825) where it was a Float division (0.33333334); at the root
  under a Float destination (`t.f=a1/180.0`) it is still the Float
  quotient. Guess: both follow from the spec rule "A constant with a
  point is read by its operands" (0.07 beside a Word a Float; 180.0, exact
  in 16.16, a Quick); whether the two WBSNAKE forms may differ is not
  checked against the spec.
* LINE_TORUS4/5: 3.3 brings the original's value back. The pushed state
  gives -9 where 1.95 gives -10 (`u.w=qs*0.55+120`, a negative Quick times
  a constant below 1 into a Word); which commit introduced that was not
  searched.

### Open for the coordinator

* Level 5 for #1231 by the rule; the value changes above belong to the
  class reading of 3.3, not to #1231. Decide which row or issue names
  them (CHECKS and WBSNAKE: results that differ from the original;
  LINE_TORUS: a deviation of the pushed state that 3.3 removes).
* Not covered: the AB3 mode list (corpus_cd_ab3_prev, the same 11 names
  by design.md); CD sources that do not compile are in no comparison.

## Check 2: the NOT taken by a Float operation

**In the pushed state: yes.** f7659772d has the bug; main has it fixed.

### Measured (corpusrun case; `f.f=2.5 : b.b=3`, `q=1.5`)

| Expression | expected | b5aeeb62c^ | b5aeeb62c | f7659772d (pushed) | main | 1.95 / 2.10 |
|---|---|---|---|---|---|---|
| `rw.w=((Not b)+f<0)` | -1 | -1 | 0 | 0 | -1 | -1 / -1 |
| `If (Not b)+f<0 Then r=1` | r=1 | 1 | 0 | 0 | 1 | 1 / 1 |
| `If f+(Not w)<0 Then r=1` (w.w=3) | r=1 | | | 0 | 1 | Illegal Operator for Type |
| `rq.q=q+(f+Not b)` | 0 | Illegal Operator for Type | Illegal Operator for Type | 3.96875 | 0 | Illegal Operator for Type |
| `rf.f=f+Not b : rl.l=rf*2` | -3 | | | -3 | -3 | Illegal Operator for Type |

b5aeeb62c and its parent ran with the CD's libraries, the pushed state
and main with their own (the pushed state also with the CD's: the same
values).

### The commit

* The faulty path is in `typed()` of `programs/blitz2/src/exprtyping.c`:
  a NOT (bit operator, shift) reached with a Float format from a
  comparison or a Float expression is typed by its own operands and its
  node then marked `n->t = ET_FLOAT` ("its result taken as a Float").
  Written in 38eefbeae (2026-11-25, "exprtyping: the typing pass of rule
  P+ over the finished tree", compiled by the host test only; the lines
  780-796 there, 1758-1787 before the fix).
* It reaches the compiler with b5aeeb62c (2026-11-26, "blitz2: every
  operation typed by its own operands and the wanted type (rule P+)"),
  which links the pass into blitz2: measured, the parent gives -1, the
  commit 0.
* Both are ancestors of f7659772d (`git merge-base --is-ancestor`), and
  b5aeeb62c is in origin/main.
* The form under a Quick destination (`rq.q=q+(f+Not b)`) is still
  refused at b5aeeb62c and compiles, with the wrong value, in the pushed
  state. Guess from the diff, not measured: since 0ed6aa293 (4.1, the
  early refusal of NOT removed), also an ancestor of f7659772d.
* Fixed by b1e669779 (the node no longer marked: `if (!save || c->tsr)
  return T;`).

### Open for the coordinator

`(Not b)+f<0` is a form the original compiles with the right value, so
the pushed port has a regression against the original there since
b5aeeb62c; the fix has no issue of its own (the tests carry
`extension = 1235`). Decide whether it gets an issue and `fixed = N`
(CLAUDE.md rule 4, a bug that is not in the original).
