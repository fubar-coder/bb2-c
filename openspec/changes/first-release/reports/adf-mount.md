# Two ADFs in DF0: and DF1: (task 1.3)

2026-12-13, Amiberry as `tools/lib/amiga_emulation` starts it (worktree
of `first-release` at `b38426c41`), a one-off job, not committed.

## The images

Written with `hdftool create` (task 1.2), date 17878 (2026-12-13):

```
hdftool create --volume BB2C --days 17878 w.adf --mkdir userlibs \
  --put blitz2 build/amiga/blitz2/blitz2 --put ReadMe LICENSE
hdftool create --volume BB2C-Extras --days 17878 e.adf \
  --put blitz2-compiler build/amiga/blitz2/blitz2-compiler
chmod 444 w.adf e.adf
```

## The session

The configuration lines on top of the machine's template (`a500.uae`,
`default.uae`), which have one drive:

```
amiga_run --machine a500|a1200 --cold --set floppy0=.../w.adf \
  --set floppy1=.../e.adf --set floppy1type=0 --set nr_floppies=2 \
  --timeout 120 --dir WORK run.script
```

`run.script`:

```
Dir >TEST:dir0.txt BB2C:
Dir >TEST:dir1.txt BB2C-Extras:
Dir >TEST:df1.txt DF1:
Info >TEST:info.txt
```

## Result

Both machines ran the script to its end (exit 0), the A500 (Kickstart
1.3, Workbench 1.3.5) and the A1200 (3.1). `Dir BB2C:` listed
`userlibs (dir)`, `blitz2`, `ReadMe`; `Dir BB2C-Extras:` and `Dir DF1:`
listed `blitz2-compiler`. `Info` on the A500:

```
DF1:      880K     487    1271  27%   0  Read Only  BB2C-Extras
DF0:      880K      81    1677   4%   0  Read Only  BB2C
```

and on the A1200 the same volumes (`837K`, the size 3.1's `Info` gives
without the root and bitmap). The free blocks are those `hdftool create`
printed (1677 and 1271).

Write protection: an ADF whose host file is read-only (`chmod 444`) is
mounted `Read Only`; the SHA-256 of both images was the same after the
sessions. The emulator tests of group 4 use this so that nothing is
written to a floppy.

So the raw-hardfile fallback of design.md, "Risks", is not needed.
