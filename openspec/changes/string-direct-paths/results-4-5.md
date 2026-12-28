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
