# Results of task 6.1: Len and Asc of elements and fields

## Cycles

Cycles per call (`ctest -R perf_bstr`, the larger of two runs). "before"
from the table in `design.md` (main a49e3ce5e). The strings have 21
characters; the time does not depend on the length any more.

| Loop | Statement | before | after | original | budget |
|---|---|---:|---:|---:|---:|
| `bstr.lenel` | `c=Len(s$(3))` | 713.2 | 108.6 | 771.7 | 724 -> 113 |
| `bstr.lenfld` | `c=Len(rr\name)` | 687.3 | 82.8 | 747.3 | 700 -> 87 |
| `bstr.lenptr` | `c=Len(*pt\name)` | 689.2 | 82.9 | 747.3 | 700 -> 87 |
| `bstr.lenaf` | `c=Len(va(k)\name)` | 761.2 | 155.1 | 821.3 | 772 -> 160 |
| `bstr.lenlist` | `c=Len(nl()\name)` | 713.2 | 108.6 | 773.4 | 724 -> 113 |
| `bstr.ascfld` | `c=Asc(rr\name)` | 757.8 | 118.7 | 816.2 | 766 -> 123 |
| `bstr.ascptr` | `c=Asc(*pt\name)` | 755.8 | 118.8 | 814.3 | 767 -> 123 |
| `bstr.ascaf` | `c=Asc(va(k)\name)` | 827.4 | 190.9 | 885.5 | 839 -> 196 |
| `bstr.asclist` | `c=Asc(nl()\name)` | 780.5 | 143.1 | 837.6 | 792 -> 148 |
| `bstr.ascel` | `c=Asc(s$(3))` | not in the table | 142.9 | 838.5 | 793 -> 148 |

## Executables

Compared with the build of cbd4af506 (bytes). Every one is smaller. The
sources hold one of the forms each; no source without one changes. The
list for `-DPREV_INTENDED`: `prev-intended-6.1.txt`.

| Source | before | after | |
|---|---:|---:|---:|
| `BUI6/PACKHAMEXPLAINSSOURCE/AREXXEXAMPLE.BB2` (3 calls) | 32640 | 32532 | -108 |
| `BUI7/MARBLES/SOURCE/SCROLL.BB2` | 54836 | 54800 | -36 |
| `BUM9B/BUM9EXAMPLES1/USERCODE/DYNALIST.BB2` | 14732 | 14696 | -36 |
| `EXAMPLES/AMIGAMODE/STICKERS.BB` | 15864 | 15828 | -36 |
| `EXAMPLES/AMIGAMODE/TEXTVIEW.BB2` | 53700 | 53664 | -36 |
| `EXAMPLES/TOOLS/INTUITOOLS2.BB` (2 calls) | 134352 | 134280 | -72 |
| `compiler-let-left-string` | 32876 | 32840 | -36 |
| `expr-string-assign` | 100880 | 97388 | -3492 |
| `expr-string-len` | 33648 | 29600 | -4048 |
| `expr-string-len-error` (runtime error checking) | 19668 | 19496 | -172 |
| `expr-string-order` | 35920 | 35740 | -180 |
| `intrinsic-len-path` (new) | 51560 | 45340 | -6220 |

`expr-string-assign` tests the length of its targets in macros, so it has
many of these calls. The corpus, the examples and the site examples do not
change.
