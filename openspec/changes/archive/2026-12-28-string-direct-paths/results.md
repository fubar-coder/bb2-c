# string-direct-paths: the results

The acceptance run on 2026-12-28, compared with the state before the change
(6536f2322). The steps on their own are in `results-3.md`, `results-4-5.md`
and `results-6.1.md`.

## Tests

A clean rebuild without a warning, then the presets on main b63a87226
(`-DBLITZ2_PREV=6536f2322`, `PREV_INTENDED` from the `prev-intended-*.txt`
lists and `libs/compilerlib/compilerlib.obj`):

| Preset | Tests | Failed | |
|---|---:|---:|---|
| `all` | 3832 | 3 | `ted_ab`, `site_examples_run_rwe_1999` and `blitz2_expr_string_copied_prev`: executables that change on purpose and were missing in the lists |
| `bug-orig` | 28 | 21 | all on purpose (open original bugs) |
| `originals` | 2284 | 2 | `memory_a500` (below); `bug_orig_datelib_numdays_short_field__short_field_originals` |
| `perf` | 32 | 0 | |
| `site` | 25 | 0 | |

The datelib test filled the string work area with an assignment of a literal,
which no longer goes through it; it now uses `UCase$`. With the lists
completed, that test corrected and the reference values set, all of the
failed tests outside `bug-orig` pass, and `host` too (278). The output of
every program is unchanged.

## Cycles

Strings of 21 characters, those of the `Select` 5; "original" is the CD's
compiler with its libraries.

| Statement | before | after | original |
|---|---:|---:|---:|
| `r$=a$` | 1211 | 459 | 1368 |
| `r$="Hello, World of Blitz"` | 1153 | 451 | 1310 |
| `r$=s$(k)` | 1256 | 505 | 1414 |
| `r$=a$+b$` | 2142 | 1020 | 2319 |
| `r$="Greetings: "+a$` | 1923 | 968 | 1930 |
| `*pc\name=a$+b$` (keeps its code) | 2160 | 2158 | 2337 |
| `If a$=b$` | 2133 | 746 | 2931 |
| `If a$="Hello, World of Blitz"` | 2075 | 740 | 2874 |
| `If s$(k)<s$(m)` | 2192 | 806 | 2990 |
| `Select` with five constant Cases, the first matches | 5015 | 4321 | 4497 |
| the last matches | 9163 | 5582 | 7765 |
| none matches | 9141 | 5539 | 7708 |
| `Len(s$(3))` | 713 | 109 | 772 |
| `Len(rr\name)` | 687 | 83 | 747 |
| `Asc(rr\name)` | 758 | 119 | 816 |

## Sizes of the executables

| Sources | changed | larger | smaller | sum | largest growth |
|---|---:|---:|---:|---:|---|
| the CD's programs that compile (496) | 80 | 21 | 59 | -14256 | 192 (`PUBSCREEN.BB2`, 28012 to 28204) |
| the corpus, without runtime error checking and with it | 58 | 26 | 32 | -4916 | 72 (`t144_anim`) |

The largest reductions on the CD: `QUIKASM.BB2` 4556 bytes, `CONVERTH.BB2`
1404, `STARTREK.BB2` 1400. A program grows when it has few places that become
shorter and takes a routine of compilerlib for them.

## The compiler

| | before | after | |
|---|---:|---:|---:|
| `blitz2-compiler` | 222136 | 224844 | +2708 |
| `ted` with the compiler in it | 279540 | 283064 | +3524 |

Free memory on the a500 (`memory_a500`), the lower of two runs:

| Point | before | after | |
|---|---:|---:|---:|
| memsrc loaded | 236880 | 233384 | -3496 |
| memsrc compiled | 154528 | 151080 | -3448 |
| zombies loaded | 228224 | 224752 | -3472 |
| zombies compiled | 190880 | 187640 | -3240 |

The user accepted this on 2026-12-28; the reference values are the new ones.
