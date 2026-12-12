# Library access sites (task 2.1, design D2)

The audit of every address blitz2 forms from a library structure, on the
code of task 2.1 (base: main df5692c97). Every read of a library's code
goes through `libread` (`asmlibs.c`; `libcodew`, `libcodel` read a word, a
long through it) with a library offset as in the file; `libcodeaddr` is
the one place that hands out an address of resident code. Code offsets
count from `LIBREC(l)->codeoff`; `maxinfo` is used only for the max-info
block.

## How the sites were found

In `programs/blitz2/src/*.c` and `*.h` (without `libhdr.c`, `libcode.c`):

```
grep -nE '\(UBYTE \*\) ?\(?(bl|l|lib|blib|ol|s)\)? *\+|\(const UBYTE \*\) ?(bl|l)\b *\+|\(ULONG\) ?(bl|l)\b *\+|maxinfo|LIBMAX_' *.c *.h
grep -nE 'sub - \(UBYTE \*\)|\(e - (10|14|26)\)|W_\(p - |L_\(p - ' *.c
grep -n 'struct blitzlib' *.c *.h      # every function that has a library
grep -n 'outaddr|->relocs|nrelocs|errchkoff' *.c
```

and every function with a `struct blitzlib *` read through (`asmlibs.c`,
`libcall.c`, `eval.c`, `compile.c`, `tokens1.c`, `data.c`, `stmts.c`,
`ab3libs.c`). The sub records (`looktoke`, `b2findtoke`) and the token
nodes are pointers into the header. No file outside `programs/blitz2/src`
forms an address from a library structure (TED, the debugger and
`debuglib` walk the token list, design "Context"). `ab3libs.c` loads and
frees libraries only.

## Code reads: converted

| Site (after the change) | What it reads | Now |
|---|---|---|
| `asmlibs.c:1117-1134` `uselib3a` | the copy of the code into the library area (from the code start to the end or to `errchkoff`) | one `libread` of the words that fit; the rest passed with `nomemleft` as the word loop did |
| `asmlibs.c:1148` `uselib3a` | the word at each relocation (a `tokejsr` form when negative) | `libcodew`; for a header relocation (below the code start) `libread` reads the header |
| `asmlibs.c:1152`, `1159` `uselib3a` | relocation offset into the copy, relocation value | `codeoff` instead of `maxinfo` |
| `asmlibs.c:1300`, `1317` `tokecode` | the first word of a routine (`$Axxx`) | `libcodew` |
| `asmlibs.c:1303` `tokecode` | the routine's address in the program | `codeoff` instead of `maxinfo` |
| `asmlibs.c:1348`, `1355` `handlejsrs` | form and token of a `tokejsr` at a relocation | `libcodew` (a header relocation: the header, as above) |
| `asmlibs.c:1356` `handlejsrs` | the `tokejsr`'s address in the program | `codeoff` instead of `maxinfo` |
| `asmlibs.c:1394-1409` `uselib2` | the dependency list of `initsub`/`finitsub` | `libcodew`: in the header for `acidlibs` and `deflibs`, in the code for RWE userlibs (design, "Findings", group 1) |
| `libcall.c:1205` `doajsr2` | constant evaluation: `jsr` into the library in memory | `libcodeaddr` (only `LIBF_CONSTOK` libraries; `uselib3a` refuses others) |
| `libcall.c:1209-1230` `doajsr2` | the `$A0xx` prefixes, the inline length, the `Dc.l` of a Blitz-mode variant | `libcodew`, `libcodel` on an offset instead of a pointer |
| `libcall.c:1234-1243` `doajsr2` | the inline code (`pokecode2`) | `pokewd(libcodew(...))` word by word over the same range (at least one word, as `pokecode2`) |
| `libcall.c:1250` `doajsr2` | the routine's address in the program | `codeoff` instead of `maxinfo` |
| `libcall.c:1295-1316` `ajsruse` | the walk of `doajsr2` without code | `libcodew`, `libcodel` |

## Header reads and writes: not converted (the header stays in memory)

| Site | What | Why not |
|---|---|---|
| `asmlibs.c:1106-1113` `uselib3a` | max-info block: shift, the object variable written (`W_(p - 6) = varoff`), use sub | max-info block (`maxinfo`) |
| `asmlibs.c:1261-1320` `tokecode` | the sub record of the token (forms, register lists, error fields), `sub - bl` | header (sub records) |
| `asmlibs.c:1435-1470` `looktoke`, `b2findtoke` | token node links | header |
| `asmlibs.c:1721-1805` `fixlibs` | the token table walk, links written, `maxinfo` | header; also sets `codeoff` and `code` (below) |
| `libcall.c:1003-1050` `makefinits` | max-info block, the Free sub record (`bl + 6 + L_(e - 10)`) | max-info block, header |
| `libcall.c:1088` `tokejsr` | `sub - bl` | header offset |
| `libcall.c:1099-1123` `userjsr`, `cutejsr`, `makelibsub` | sub record `bl + 6 + off` | header |
| `libcall.c:1132-1165` `makelsub3`, `libcall.c:1336-1380` `jsruse3` | register lists and the error/routine longs of a sub record | header; the routine offsets go to `doajsr2`/`ajsruse` |
| `libcall.c:1449` `sendmd` | max-info word | max-info block |
| `libcall.c:1493-1507` `toreg` | max-info block | max-info block |
| `tokens1.c:240-300` `getmaxlib`, `dofree`, `douse` | max-info block, Use/Free sub offsets | max-info block; the subs go to `makelibsub` |
| `eval.c:3400-3500` `fetchit`, `usedemit`, `domaximum` | max-info block | max-info block |
| `eval.c:3719-3735` `amigalib`, `stmts.c:655-670` `stamigalib` | the sub record of an OS call | header |
| `compile.c:1013-1030` `calcmaxs` | max-info block | max-info block |
| `data.c:1492-1500`, `1528-1532`, `1607-1611`, `1735-1751` | the maxima (read, written, saved), `maxit`'s object name | max-info block, header |

## The record and the loaders

- `structs.h` `struct librec` (24 bytes) and `LIBREC(l)`: `code`, `filepos`
  (0: the code is in memory), `codeoff`, `allocsize`, `group` (`LIBG_*`),
  `hunksize` (the hunk header's last long, which the record keeps:
  `linklibgroup` reads it again at every `loadlibs` for `compilerlib`).
- `linklibgroup` (`acidlibs`, `deflibs`, `compilerlib`, AB3 mode's four
  files through `loadlibgroup`): the record in the hunk header in front of
  each structure, `allocsize` 0.
- `loadalib`: the record starts the allocation (`allocsize` = 24 + the
  hunk); a structure of 0 long words is still left out silently.
- `fixlibs` sets `codeoff` = `maxinfo` and `code` = the byte there from
  its walk (the header is as in the file); the loader of group 3 takes it
  over.
- `freelib` frees a library of its own allocation (record and structure,
  relocations), used by `freeblitzlibs`, the failure path of `loadalib`
  and `ab3libs.c` `ext_loaduserlibs`.

## Differences from the list in design "Context" (2026-12-05)

The line numbers moved (`uselib3a` 1082-1170, `tokecode` 1300/1317,
`handlejsrs` 1346, `doajsr2` 1198-1251, `ajsruse` 1295, `sendmd` 1435,
`maxit` `data.c:1735`). No new kind of code access: the compiler commits
since then (#1349, 0f41ad3f6 and others) changed which libraries are used,
not how their code is read. The list did not name these sites, all
header or max-info reads: `makefinits`, `makelibsub`/`makelsub3`/`jsruse3`,
`toreg`, `dofree`/`douse`, `usedemit`/`fetchit`/`domaximum`, `calcmaxs`,
the maxima in `data.c`, `amigalib`/`stamigalib`. `uselib2` reads the code
for userlibs whose `initsub`/`finitsub` lie in the code (named "header" in
the list): converted.

## The errors of a read from the file and their tests (task 3.4)

`libfileread` (`asmlibs.c`) gives the three errors of design Q2 (a)
through `err` at the current line; each has an extension test of #1368 in
`tests/blitz2/` that fails when its error is taken out (checked once by
hand, design.md "Findings", group 3, part 2):

| Error | Where | Test |
|---|---|---|
| "Library file not found: blitz2:acidlibs" | `libfilestat` fails or `Open` fails at the first read of a compile | `libfile-renamed` |
| "Library file changed: blitz2:acidlibs" | size or date differ from those of the load | `libfile-resized`, `libfile-truncated`, `libfile-redated` |
| "Library file not readable: blitz2:acidlibs" | `Seek` fails or `Read` gives fewer bytes | `libfile-readfail` (inject `readfail=acidlibs/1+1`) |

Not tested: out of memory at the read. The temporary buffer of
`uselib3a` (`libtmpread`) and the kept relocations (`libkeep`) are
allocated with `doallocerr`, which gives `nomemerr` ("Out of Memory").
The runner has no memory eater (a process that leaves only so much memory
free); inject's `allocfail` fails allocations by size, and the size of
both allocations is that of a library's code and relocations, which
changes with every change of the library, so a test pinned to it would
break with unrelated library work. The path is the one of every other
`doallocerr` of the compile.
