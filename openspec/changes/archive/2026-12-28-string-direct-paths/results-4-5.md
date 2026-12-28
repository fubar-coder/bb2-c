# Results of the tasks 4.1, 4.2 and 5.1: comparisons and Case

"before" is main cf8a2f237 for the cycles and main 00b9df197 (with 3.2 and
3.3) for the sizes. Cycles per call from `ctest -R '^perf_(bstr|bselect)$'`
(the larger of two runs), "original" from the table in `design.md`.

## Comparisons (tasks 4.1 and 4.2)

| Loop | Statement | before | after | original | budget |
|---|---|---:|---:|---:|---:|
| `bstr.strcmp` | `If a$=b$` | 2133.2 | 746.1 | 2930.5 | 2158 -> 755 |
| `bstr.strcmplit` | `If a$="Hello, World of Blitz"` | 2075.1 | 739.6 | 2874.3 | 2099 -> 749 |
| `bstr.strcmpel` | `If s$(k)<s$(m)` | 2192.3 | 805.5 | 2989.8 | 2220 -> 815 |

The strings have 21 characters and are equal, the longest case. The three
forms of the length test are in `design.md`, section 2d.

### Executables

47 sources of the CD change, 45 of them smaller, 8472 bytes less in all (they
are compiled, not run). The six that save most and all that grow:

| Source | before | after | |
|---|---:|---:|---:|
| `EXAMPLES/MARKSDEMOS/QUIKASM/QUIKASM.BB2` | 215672 | 212980 | -2692 |
| `EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2` | 107676 | 106900 | -776 |
| `BLITZ2_PDDISK_3/STARTREK/STARTREK.BB2` | 91940 | 91196 | -744 |
| `INTERNET/DUNGEN/DUNGEONEX.SRC/EXPLORER1.4.BB` | 99020 | 98476 | -544 |
| `EXAMPLES/AMIGAMODE/CONVERTH.BB2` | 30152 | 29736 | -416 |
| `BUM9B/BUM9EXAMPLES1/NIGEL_3D/FUN_EXAMPLE0.BB2` | 17040 | 16692 | -348 |
| `BLITZ2_PDDISK_3/CAFFEINEFREE/CAFFEINEFREE.BB` | 96380 | 96424 | +44 |
| `EXAMPLES/SIMONSDEMOS/DUNGEON.BB` | 39744 | 39820 | +76 |

A program that still needs the work area for something else gets compilerlib's
comparison routine in addition to the string library. In the corpus 9 sources
change, and 5 examples of the website, all smaller; every output of the corpus
is unchanged. The list for `-DPREV_INTENDED`: `prev-intended-4.txt`.

## Case (task 5.1)

`Select sv$` with 5 characters:

| Loop | Cases | before | after | budget |
|---|---|---:|---:|---:|
| `bselect.stringc1` | five constant Cases, the first matches | 5014.7 | 4320.9 | 5068 -> 4368 |
| `bselect.stringc5` | the last matches | 9162.5 | 5581.6 | 9259 -> 5641 |
| `bselect.stringcn` | none matches | 9141.4 | 5539.4 | 9225 -> 5598 |
| `bselect.stringv1` | five variable Cases, the first matches | 5058.5 | 4311.8 | 5113 -> 4358 |
| `bselect.stringv5` | the last matches | 9418.7 | 5602.7 | 9517 -> 5662 |
| `bselect.stringvn` | none matches | 9410.6 | 5561.9 | 9508 -> 5621 |

The copy of the Select's string (`doselect`) is what the first value of each
group mostly contains; it stays. The lines with runtime error checking
(`bselectchk.string*`) are tightened the same way.

`bselect.popsel`, a Select of a Long, has the same code as before, byte for
byte, and measures 50.2 or 57.7: its 500 passes take 0.4 of a frame, and the
vertical blank interrupt falls into them or not. The shorter string loops in
front of it move the measurement; a waiting loop in front of it does the same.
Its budget is therefore from the larger value (54 -> 62).

### Executables

One source of the corpus (t06_flow) and 8 tests with a string Case change
beside those of the comparisons, 20 to 532 bytes smaller, every output
unchanged; no source of the CD beyond those of the comparisons. The list for
`-DPREV_INTENDED`: `prev-intended-5.txt`, together with `prev-intended-4.txt`.

## The compiler

| Commit | `blitz2-compiler` | |
|---|---:|---:|
| main 00b9df197 | 225252 | |
| the uses of the string library held back in every expression | 225228 | -24 |
| a call with a whole array or List can write a variable | 225232 | +4 |
| comparisons (4.1, 4.2) | 226000 | +768 |
| Case (5.1) | 224844 | -1156 |

The last step adds code; its own source change alone makes the binary smaller
(336 bytes of code, the rest relocations), presumably because the link-time
optimisation inlines `strletarm` and `strletdone` no longer.

`memory_a500` keeps its reference values; its criterion is still missed (3240
to 3496 bytes less free memory).
