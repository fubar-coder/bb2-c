# Results of task group 3: assignment

## Cycles (task 3.2)

Cycles per call (`ctest -R 'perf_bstr|perf_bproc'`, the larger of two runs),
"before" from one run of the same machine with the compiler of main
cf8a2f237. The strings have 21 characters.

| Loop | Statement | before | after | original | budget |
|---|---|---:|---:|---:|---:|
| `bstr.asg_s` | `r$=a$` | 1211.3 | 459.0 | 1367.5 | 1227 -> 464 |
| `bstr.asglit` | `r$="Hello, World of Blitz"` | 1152.9 | 451.4 | 1310.3 | 1168 -> 456 |
| `bstr.asgel` | `r$=s$(k)` | 1255.5 | 505.0 | 1413.9 | 1272 -> 511 |
| `bproc.pstr` | `pstr{a$}`, a local string set from the parameter | 8026.4 | 7269.9 | 10038.3 | 8102 -> 7343 |
| `bproc.fstr` | the same as a Function | 8094.6 | 7344.7 | 10114.7 | 8175 -> 7419 |
| `bproc.pgrow` | `u$="a" : u$=s$` in a Statement | 11027.3 | 9958.0 | 13322.6 | 11141 -> 10058 |

`bstr.str`, `strq` and `strfmt` are below their budgets with the compiler
before the change too (2638.1, 3211.8 and 6536.0); their budgets stay.

## Executables (task 3.2)

Compared with the build of cf8a2f237 (bytes). The list for
`-DPREV_INTENDED`: `prev-intended-3.2.txt`. Only executables differ, no
output of a program does.

| Sources | changed | larger | smaller | same size | sum |
|---|---:|---:|---:|---:|---:|
| the CD's programs (`corpus_cd_prev`) | 59 | 33 | 26 | 0 | -3884 |
| the other comparisons but the self tests | 185 | 85 | 95 | 5 | -90676 |

- The largest growth is 72 bytes: a program with one or two such
  assignments has the routine as a new unit of compilerlib and still needs
  the string library for its other strings.
- The largest gain of a CD program is 1672 bytes (`MARKSDEMOS/QUIKASM`,
  217256 -> 215584), of a test 20832 (a macro of many assignments).
- A program whose strings are all assigned this way does not contain the
  string library of the work area: four assignments 1204 bytes, with three
  strings joined in the last one 1748 (`expr-string-link`).

## Direct mode

A line that needs the work area in a program without it gives "Library not
Available in Direct Mode", changes nothing, and the program and the next
line go on (`expr-string-directmode`, with the C libraries and the CD's),
as for every library a program does not use.

## The compiler

TED with the compiler: 281072 -> 281768 bytes (+696). `memory_a500` misses
its criterion before the change already; free memory less than the reference
values (tolerance 256):

| Point | before | after |
|---|---:|---:|
| memsrc loaded | -1512 | -2184 |
| memsrc compiled | -1392 | -2136 |
| zombies loaded | -1512 | -2160 |
| zombies compiled | -1512 | -2184 |

# Two strings joined (task 3.3)

Compared with the commit before it, which removes the concatenation that
always allocates (`strcatn`, `gstrcatn`).

## Cycles

Measured as for task 3.2, "before" with the compiler of task 3.2.

| Loop | Statement | before | after | original | budget |
|---|---|---:|---:|---:|---:|
| `bstr.concat` | `r$=a$+b$` | 2141.5 | 1019.6 | 2318.5 | 2165 -> 1030 |
| `bstr.concatlit` | `r$="Greetings: "+a$` | 1922.9 | 967.7 | 1930.0 | 1946 -> 978 |
| `bstr.concatptr` | `*pc\name=a$+b$` | - | 2158.1 | 2337.1 | 2185 |

`concatptr` has a pointer in the target's path and keeps the present code
(design decision 3).

## Executables

The list for `-DPREV_INTENDED`: `prev-intended-3.3.txt`. Only executables
differ, no output of a program does.

| Sources | changed | larger | smaller | same size | sum |
|---|---:|---:|---:|---:|---:|
| the CD's programs (`corpus_cd_prev`) | 7 | 7 | 0 | 0 | +904 |
| the other comparisons but the self tests | 26 | 15 | 9 | 2 | -3144 |

- The largest growth is 144 bytes: the routine as a new unit of
  compilerlib in a program that needs the string library for its other
  strings. It is paid once.
- The largest gain is 1052 bytes (`expr-string-assign`).

## The compiler

TED with the compiler, and the free memory of `memory_a500` less than the
reference values (tolerance 256; the criterion is missed before the change
already):

| | task 3.2 | entries removed | task 3.3 |
|---|---:|---:|---:|
| TED with the compiler, bytes | 281768 | 281508 | 282132 |
| memsrc loaded | -2184 | -1968 | -2552 |
| memsrc compiled | -2136 | -1920 | -2504 |
| zombies loaded | -2160 | -1872 | -2528 |
| zombies compiled | -2184 | -1920 | -2552 |
