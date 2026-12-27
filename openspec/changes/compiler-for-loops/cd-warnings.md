# The loop warnings and errors in the CD's sources

The 724 rows of `tests/data/blitz2-cd.tsv`, compiled with `blitz2-compiler
-w all` of this change and of 9ea64eb7b, both with the CD's `acidlibs` and
`deflibs`, in volamos. Each source three times:

| Compile | Compiled | Refused | `forenter` | `popforstay` | `forleave` |
|---|---|---|---|---|---|
| with the options of its `.xtra` | 495 | 0 | 0 | 0 | 0 |
| release (`-r`) | 491 | 0 | 0 | 0 | 0 |
| its `.xtra` with runtime error checking switched on | 495 | 0 | 0 | 0 | 5 |

"Refused": compiled by 9ea64eb7b and not now. No source gives one of the two
errors. The release executables of both compilers are byte-identical (the
checked ones hold addresses of the compiler's memory in their trap records;
`corpus_cd_prev` compares them with those left out). The other messages are
the same.

The five places, all in loops with a constant end and step, which have
something on the stack with runtime error checking only:

```
BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2:324: warning: Goto out of a For loop without Pop For [forleave]
BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2:337: warning: Goto out of a For loop without Pop For [forleave]
BLITZ2_PDDISK_1/ZOMBIES/ZOMBIES.BB2:933: warning: Goto out of a For loop without Pop For [forleave]
BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2:154: warning: Goto out of a For loop without Pop For [forleave]
BLITZ2_PDDISK_3/TURBOHOCKEY/TURBOHOCKEY.BB2:155: warning: Goto out of a For loop without Pop For [forleave]
```

`BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2` needs a resident that is not on the CD
and does not compile on the command line. As text and without its options it
gives `forleave` at the lines 328 and 329, with runtime error checking.

## Against the scan of the text

`decisions/tasks/1440-for-plan-data/forjump.py` over the 640 sources that
detokenise finds 27 Gotos out of a loop, 18 of them with a Pop For in the same
or the previous line, and no jump into or between loops. The other nine are the
seven above and two whose loops a Pop For has removed:

- `EXAMPLES/MARKSDEMOS/CCK/CCK.BB2:235`: two Pop For stand twelve lines above, in
  the same If block. The scan looks one line back.
- `EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2:3176`: a Pop For stands five
  lines above, in the same If block.
