# AmiBlitz3 source compatibility: plan

> As of 2026-10-31 (revised the same day: the goal is source
> compatibility, not a library variant). A plan, nothing is built. Basis:
> the change lists of this directory ([compiler.md](compiler.md),
> [deflibs.md](deflibs.md), [acidlibs-a-l.md](acidlibs-a-l.md),
> [acidlibs-m-z.md](acidlibs-m-z.md), [userlibs.md](userlibs.md)),
> `docs/formats.md` §1.3 and §7 (`shared/xtra`), the loader of our
> blitz2 (`programs/blitz2/src/asmlibs.c`), AmiBlitz3's compiler source
> (`Sourcecodes/Amiblitz3/Compiler/`), `Docs/Amiblitz3.guide`, and
> measurements with `bbsrc tokens` and a throw-away scanner over AB3's
> sources. Guesses are marked "(guess)". `@xxxxxxxx` =
> `AmiBlitz/AmiBlitz3@xxxxxxxx`.

## Goal and result

**Goal** (decided by the user): when blitz2 gets a source it recognises
as an AmiBlitz3 source, it compiles it with AB3's semantics: AB3's
compiler language and AB3's libraries (`baseLibs`, `csLibs`, `utilLibs`,
`OsLibs`, its userlibs and residents), **loaded as AB3's binary files**,
not ported to C in this step. TED and AB3's IDE stay out of scope. BB2
sources compile exactly as today.

**Result:**

* Feasible in stages. The library side needs little in the compiler
  (a loader for BigLibs without end mark, a flat userlibs directory,
  AB3's residents, AB3's own token table); the bulk is AB3's language.
* **Pin AmiBlitz3 v3.14.0** (`@58a11658`, 2026-10-19): the latest
  release; its libraries and compiler are identical to HEAD `@b1a9dee1`
  (only documentation changed since), and its example sources match its
  libraries.
* **Recommended form:** one source tree, a second program `blitz2-ab3`
  that has BB2 *and* AB3 mode and switches **per source** at run time.
  The default `blitz2` has no AB3 code; `blitz2-ab3` must give the same
  executables as `blitz2` for every BB2 source. (Built first with
  `-DBLITZ2_AB3`; since 2026-11-01 both programs link one core and
  differ by its extension points, section "Structure".)
* A static scan of AB3's 226 example programs (`Sourcecodes/Examples`,
  `Templates`) estimates what compiles after each phase: about **60 %**
  after the AB3 mode itself (text sources, AB3 libraries and tokens),
  **76 %** after directives, string escapes and optional parameters,
  **82 %** after FPU types, **96 %** after the 68020 assembler (upper
  bounds, guess; details in section 3).

## Measured facts

* **Tokens** (`bbsrc tokens`; joined BigLibs, see 2 and the spike result):
  BB2 2.10 has 1611 library tokens; v3.14.0 has 4435 (239 libraries:
  baseLibs 33, csLibs 32, utilLibs 101, OsLibs 73). 225 of BB2's library
  tokens have another number in v3.14.0 or are gone (167 in v3.11.4, 125
  in AB2 = SVN r1 `@ea8c25c7`; 688 of r1's tokens moved by v3.14.0).
* **AB3's compiler token table** (`Amiblitz3` binary): 218 tokens against
  our 210. `SYNTAX` ($8014) and `EXTB` ($803B) take the two `Jimi`
  slots, `Chip` replaces `MOVEP` ($807F), `BSS` replaces `TAS` ($80AD),
  `RunErrsOn`/`RunErrsOff` are spelt so, new: `USELASTPATH`, `RegLoad`,
  `RegSave`, `Object`, `USEPATH2`, `LastRunErrsMode`, `KEEP`, `OPTIMIZE`
  ($80D4–$80DB).
* **Sources**: since `@9f5e7b8c` (SVN r444, 2014) AB3 keeps its sources
  as ASCII `.ab3` with the embedded header (formats.md §7); the
  repository has 221 `.ab3` examples, 570 `.ab3` includes, 8 templates,
  68 test programs (`Sourcecodes/Amiblitz3/Tests`), and still 156
  tokenised `.bb2`/`.bb` (AB2-era numbering).
* **Directives used** (examples, templates, includes): `OPTIMIZE` 191
  times – 7 (68020 + FPU + new syntax) 110, 5 (68020 + new syntax) 53,
  4 22, others 6; `SYNTAX` 159 times – 2 101, 6 48, 4 9, 1 once.
  Residents in the headers: `all.res` 130, `amigalibs.res` 27, a few
  others.
* AB3's own CLI mode: `Amiblitz3 -s SOURCE -e EXE [-r|-d] [-dump …]`
  (`AmiBlitz3.ab3` 548 ff.) – usable as the test reference.

## 1. Detecting an AB3 source and switching mode

### Detection

`shared/xtra` already classifies a source (`xtra_detect`): `BB22` at the
start → RWE's BB22; a `$00` byte → tokenised (TED); first line
`; XTRA` → AB3; other text → AB3 if the name ends in `.ab3`, else plain
text. Proposed rules for blitz2:

| Source | Mode |
|---|---|
| text with embedded header, or name `*.ab3` (`XTRA_T_AB3`) | AB3 |
| text without header, other name (`XTRA_T_TEXT`, e.g. `.bb`, `.ab2`) | an option; default open (decision) |
| tokenised with an AB3 `.xtra` (15-entry switch block, since `@bdae3f9e` 2026-01; formats.md §1.3) | AB3 |
| tokenised otherwise (`XTRA_T_TED`, `XTRA_T_BB22`) | BB2, unless the option says AB3 |

Tokenised AB3 sources are only reliable if written with the pinned
state's token numbers: an AB2-era `.bb2` (r1 numbering) read with
v3.14.0's list gives other commands. A token heuristic (tokens BB2 does
not have: compiler $80D4–$80DB, library numbers BB2 lacks) is good for a
*warning*, not for switching (guess: too many false decisions).

### Where the mode applies

blitz2 gets its source from TED (comdata, lines already tokenised with
BB2's tokens; architecture.md §3). With TED out of scope, AB3 mode is
reached through a **command-line compile**: `blitz2-ab3 -s SOURCE -e
EXE` modelled on AB3's CLI (same option names, so AB3 build scripts
work), and through the headless batch stub of the tests
(`tests/corpus/amiga/tedstub.c`). blitz2 then reads the file itself,
detects it, reads the embedded header (`xtra_load`, `XTRA_T_AB3`) for
options, residents and object maxima, and tokenises the text with AB3's
token list (AB3's rules, `LoadSource`/preprocessor in
`CLIModeSupport.ab3`; whether TED's core tokeniser can be shared via
`shared/` is to be checked, guess: mostly). Includes (`INCLUDE`,
`XINCLUDE`, extension fallback `.ab3`/`.ab2`/`.bb2`, search order:
include directory, source directory, executable directory) are read and
tokenised the same way. The mode is the main source's and holds for the
whole compile (one program); includes follow it (guess: AB3 does the
same). The library set is chosen per compiled program: it is reloaded
only when a compile has another mode than the one before (a CLI run
loads once anyway).

**Mixed includes** (decided 2026-10-31): an include in *text* form is
tokenised in the program's mode. A *tokenised* include of the other
mode (an AB3 program including a tokenised BB2 file, or the other way
round) is **rejected** with a clear error: its token numbers belong to
the other library set. Converting it by name (detokenise with its own
token list, tokenise with the program's) is added only when real
sources need it.

### One blitz2 with a run-time mode, or a separate build?

| | Run-time mode in the one `blitz2` | Separate `blitz2-ab3` build (AB3 only) | **`blitz2-ab3` with BB2 + AB3 mode (recommended)** |
|---|---|---|---|
| Default `blitz2` byte-identical | no (new code in it; acceptance only functional, deviation to be named in every commit) | yes | yes (`#if BLITZ2_AB3` off; since 2026-11-01 its results, section "Structure") |
| Per-source switch | yes | no | yes |
| BB2 behaviour of the AB3-capable binary | must be proven | – | must be proven: same executables as `blitz2` over corpus, bug-orig, CD sources |
| Library sets | BB2 and AB3 libraries have the same numbers: only one set loaded; a switch reloads (as menu item 8 "reload libs") | AB3 only | as the first column |
| TED session | must stay BB2 (TED has BB2's token list) | – | same |

Recommended: the third column. A later decision can make `blitz2-ab3`
the default once the tests show identical BB2 results.

## 2. Loading AB3's libraries, and what the compiler must provide

**Files.** AB3 loads `Blitz3:BlitzLibs/baseLibs`, `utilLibs`, `OsLibs`,
`CsLibs` (paths from tool types) and every file of the flat directory
`BlitzLibs/UserLibs` (no subdirectories, unlike BB2's
`userlibs/DIR/`); residents from `BlitzLibs/Residents`. In AB3 mode
blitz2-ab3:

* loads the four BigLibs with `loadlibgroup` in AB3's order (base,
  util, OS, cs). Each v3.14.0 file ends with the end mark (a long 0),
  and AB3's own loader (`load_biglibsfile`) stops at it as ours does
  (spike result below), so the loop needs no change; it is only called
  four times instead of twice;
* scans the flat userlibs directory, and replaces a loaded library of
  the same number by a userlib (`@7ab0350b`);
* loads residents from the header's `Residents` list (up to 8, AB3
  warns after 7) relative to the residents directory. The `.res` format
  is the same (formats.md §2.1); its macros carry AB3 token numbers,
  and its NEWTYPEs can use AB3's type `.d` (double, `newtype_double`) –
  the resident loader must know that type;
* uses AB3's compiler token table instead of BB2's (a second static
  token chain in `main.c`, chosen per mode; the libraries append to the
  chain of the mode).

**Number ranges.** AB3's tokens stay in BB2's scheme ($8000 + library ×
128 + index, libraries 1–255; system libraries by their 16-bit numbers),
so `fixlibs`/`findtoke` need no change (guess, to verify with the token
check below). BB2 and AB3 libraries share numbers, so never both sets
at once.

**What AB3's libraries expect from the compiler** (from compiler.md and
the acidlibs notes; the last column is the result of the spike of
phase 0, section "Spike result" below: *needed* = BB2-language programs
fail without it, *not needed* = they work without it, *unknown* = not
reached by the spike):

| Entry / convention | Called by AB3's compiler for | Without it | Spike |
|---|---|---|---|
| strings2lib `$C703` setfpumode | every program (`OPTIMIZE` 2) | printlib/vallib use the non-FPU paths | not needed (FFP `Print`/`Str$`/`Val`/`Sin`/`Sqr` correct); with G6 |
| strings1lib `$C602`/`$C603` | `StringBuffer` option of the header | default buffer | not needed (the init gets the buffer size from `makessize` as in BB2) |
| runerrlib `$C320` checkpointer, `$C31F` updatestack | runtime checks | fewer checks | not needed (runtime error checking on works with BB2's entries) |
| arrayslib `$C405`/`$C406` | `Dim KEEP` | `Dim KEEP` impossible | not needed for G1 (G5) |
| arrayslib `$C403`/`$C404` + list size in d4 | `Dim List` (BB2 has the same entries and `setles`) | – | not needed (BB2's `Dim List` works, also the dynamic `Dim List x(0)`) |
| staticslib `$C502`–`$C509` | temporaries of AB3's code generation | not called by BB2 code | not needed |
| lmullib/ldivlib `$CA02`/`$CB02` | 68020 mul/div (`OPTIMIZE` 1) | `$CA00`/`$CB00` as BB2 | not needed (G7) |
| exitslib `$C801` | exit handlers | – | not needed (not called; programs end normally) |
| memlib pools, 40-byte list header (fields from −32 unchanged) | internal to the libraries | nothing for the compiler | not needed (lists of newtypes and strings, 8000 items, `ClearList`) |
| debuglib `$D50A`, ComData `$EEE9`, dhandlerlib | AB3's debugger/PED | out of scope: AB3 mode compiles without the debugger | unknown (out of scope; AB3's debuglib ends at `$D50A`, BB2's at `$D50F`) |
| math library of `^` (`mathq`: BB2 library 192, AB3 library 44, token `$1601`, `AmiBlitz3.ab3` 14565) | every float power | `^` fails: "Library not Found" | **needed** |
| init conventions of `makeLibInits` (varslib, debuglib, strings1lib, exitslib, datalib, dhandlerlib; memlib then `alstat`/`setmaxs`) | every program | – | not needed (AB3's are BB2's) |
| compile-time plugins (`$12345678` in a sub, `AmiBlitz3.ab3` 9303) | – | – | not needed (no library of v3.14.0 has one) |
| residents: names relative to `BlitzLibs/Residents` | header `Residents` | BB2 needs a full path | **needed** (the `.res` itself loads unchanged) |

## 3. The language changes in our blitz2, by what sources need

**Test set.** A throw-away scanner (comments and strings separated,
includes followed transitively through `Sourcecodes/Includes` and the
source directory) looked for each feature in the 226 programs of
`Sourcecodes/Examples` and `Templates`, and in the 68 programs of
`Sourcecodes/Amiblitz3/Tests`. 9 respectively 3 have an include that
does not exist in the repository. A program counts as compiling after a
phase if all its features are in the phases so far. This is an **upper
bound** (guess): the scanner sees only the listed features, not
semantic differences (new syntax mode, type rules, code generation), and
counts 68020 code even inside `CNIF` blocks.

| Phase | Features | Examples (226) | Tests (68) | C effort (guess) |
|---|---|---|---|---|
| G1 AB3 mode | text sources and includes, embedded header, AB3 token table, AB3 binary libraries and residents (section 2) | 136 (60 %) | 44 (65 %) | 1500–2500 lines |
| G2 directives | `SYNTAX` (accepted; checks later), `OPTIMIZE` (bit 4 "new syntax": about 10 branch points in AB3's compiler, e.g. local labels, global `SHARED`, assignment shortcut), line joining `@@` (AB3 mode, independent of `OPTIMIZE`), `RunErrsOn`/`Off`, `LastRunErrsMode` | 153 (68 %) | 54 (79 %) | 500–1000 |
| G3 strings | escapes `\n`, `\XX`, `\Rnn`, `\__THIS_FUNCTION`, `\__CODELINE`, `\__DATE__` …, `@"ABCD"` | 163 (72 %) | 54 | 300–500 |
| G4 procedures | optional parameters `@p` (missing = −1/""), up to 10 parameters, `FAST` | 172 (76 %) | 57 (84 %) | 800–1500 |
| G5 small | `USELASTPATH`, `Null`, casts `(.type)`, `Dim KEEP`, `Dim List a(0)`, constants in `Data` | 176 (78 %) | 60 (88 %) | 500–800 |
| G6 FPU | types `.d`/`.f` on the FPU, `RegLoad`/`RegSave`, `OPTIMIZE` 2 code generation, `setfpumode` | 186 (82 %) | 62 (91 %) | 2000–3000 |
| G7 68020 assembler | `MULU.L`/`DIVU.L`, `EXTB`, scaled index `(a0,d0*4)`, other 020 modes; `OPTIMIZE` 1 code | 217 (96 %) | 65 (96 %) | 800–1500 |
| G8 checks and code equality | `SYNTAX` 1/2/4/6 type checks (only reject bad code), function optimizer, `HUNK_SYMBOL` names, A6 handling, jump/`moveq` optimizations | – (needed for AB3's error behaviour and for byte-equal executables) | – | 2000–4000 |

Most frequent AB3-only names in the examples (needing AB3's libraries
in G1): `BlitzMsgPort`, `DoMethodA`, the jpeg and icon V44 calls,
`BestCModeIDTagList_`, `FLen`, MUI, wizard (`WZ…`) and tag-list
commands. In all, about 6000–12000 lines of C in `programs/blitz2/src`
(guess), taken from ~240 non-cosmetic AB3 compiler commits and the
pre-2009 AB2 changes, which have no history. Every addition is an
extension point of the core (section "Structure") and active only in
AB3 mode.

## 4. Phases, tests, license

### Phases

0. **Spike** (tests only, no compiler change): AB3 v3.14.0's BigLibs
   with an end mark appended, joined in the build directory into an
   `acidlibs`/`deflibs` pair; a few BB2-language AB3 programs tokenised
   on the host (`xtra convert`, `tedsrc tok --blitz2 … --lib …` with AB3's
   lists), compiled by today's blitz2 through the batch stub. It shows
   which library conventions break without AB3's compiler (table of
   section 2). A few days.
1. **Build and mode:** `blitz2-ab3` target, CLI front end, detection,
   header, tokeniser, loader, residents, token table (G1). **Done
   2026-11-01** (OpenSpec change `ab3-mode-g1`): `blitz2-ab3` + `ab3cli`,
   tests `ab3_bb2_equivalence(_runerr)`, `corpus_cd_ab3`, `ab3_tokens`,
   `ab3_cli` (26 cases), `ab3_cli_ref` (17 cases against AmiBlitz3's own
   compiler). Of AmiBlitz3's 68 test programs the suite holds the 10
   BB2-language ones of the spike, all compile and run; the share over
   all 68 (estimate for G1: 65 %) is not measured yet. On the way: #34
   fixed (AmiBlitz3's `all.res` relies on it).
2. **G2–G5** in that order (most programs per line of code). **G2
   done 2026-11-01** (OpenSpec change `ab3-mode-g2`): AB3 mode's
   tokeniser (`shared/tokenizer`), AmiBlitz3's include rules,
   `OPTIMIZE`, `SYNTAX`, `RunErrsOff`/`LastRunErrsMode`, `BSS`/`Chip`,
   the new syntax, `@@`, global `SHARED`, `_` names, `.name` labels, the
   `+` prefix, `:@`, `#__include`/`#__debug`/`CNIF @`; `ab3_cli` and
   `ab3_cli_ref` with ten more of AmiBlitz3's test programs. Measured
   share of the 68 test programs: section "Measured share". After G2
   (OpenSpec change `ab3-function-statement`, 2026-11-01): a `Function`
   called as a statement compiles as in AmiBlitz3 (`jsr`). **G3 done
   2026-11-04** (OpenSpec change `ab3-mode-g3`, spec
   `ab3-compat/strings`): escapes in string literals and `Dc.b`,
   character literals `@"…"`, `\\__CODELINE` over lines joined with
   `@@`; section "Strings". AmiBlitz3's test programs: unchanged (48 of
   68), section "Measured share". **G4 done 2026-11-05** (OpenSpec
   change `ab3-mode-g4`, spec `ab3-compat/procedures`): optional
   parameters, up to ten parameters (7-10 on the stack), `FAST`, NewType
   return types; section "Procedures". AmiBlitz3's test programs: 50 of
   68.
3. **G6, G7** (FPU and 68020; needs an A1200/FPU machine in the
   emulator for the tests).
4. **G8** only if AB3's error behaviour or byte-equal executables are
   wanted. Taken over before it (OpenSpec change `ab3-pointer-assign`,
   2026-11-01, spec `ab3-compat/type-rules`): the rule AmiBlitz3 applies
   without `SYNTAX`, a pointer takes no basic value other than long
   (`AmiBlitz3.ab3` 23531-23572; AmiBlitz3 types the right side by the
   last variable or function outside parameters). Still open for G8:
   NewType left sides, the `SYNTAX 4` part of the check (NewType against
   NewType, casts) and every other `SYNTAX` check.

Rough total: G1–G5 about 20–40 commits, G6–G7 about 15–25, G8 open
(guess).

### Tests

* **Default unchanged:** acceptance as always (`blitz2` byte-identical);
  in addition every BB2 test (corpus, bug-orig, CD sources) with
  `blitz2-ab3` must give the same executables as `blitz2`.
* **Host:** detection and header (existing `xtra` tests extended), the
  tokeniser (inputs from memory, also broken ones), `loadlibgroup`
  without end mark (with and without, truncated input).
* **Token check:** the AB3-mode token list of `blitz2-ab3` with AB3's
  BigLibs equals that of AB3's own `Amiblitz3` with them (both through
  `bbsrc tokens`; a broken input must fail); AB3's `-dump token` in
  Amiberry as a second source.
* **Reference compiler:** AB3 v3.14.0's `Amiblitz3` in Amiberry in CLI
  mode (`-s … -e …`, OS 3.x, A1200 configuration) compiles the test set;
  per program the result is compared with `blitz2-ab3`'s: compile
  error or not, the program's output (functional equality); byte-equal
  executables only with G8. The configuration pattern is that of the
  corpus (ref/port), with AB3's files in `Blitz3:` in the emulator.
* **Test set:** `Sourcecodes/Amiblitz3/Tests` first (small, mostly
  non-interactive), then the examples that end on their own; interactive
  ones like `corpus_req`. The share that compiles is reported per phase
  (as in section 3, but measured).

### License

* We **load** AB3's binaries; we do not port or distribute them. A user
  points blitz2-ab3 at an existing AB3 installation (`Blitz3:`). For the
  tests, `cmake/fetch-originals.cmake` fetches the BigLibs, residents,
  userlibs, the `Amiblitz3` binary and the test sources at the pinned
  commit with SHA-256 (`archive/amiblitz3/…`, not in git), as for the
  CD material. That includes third-party libraries inside AB3's BigLibs
  under their own, often unstated licenses: they are only downloaded as
  AB3 publishes them, never in git or in our results.
* The compiler changes are **our C reimplementation** of AB3's language
  from reading AB3's compiler (Apache-2.0 per `LICENSE.txt`, added by
  `@2c5e1fdb` 2025-08-11 after the SourceForge page; GPL-2-or-later per
  `Docs/Amiblitz3.guide`): both compatible with GPL-3.0-or-later; keep
  attribution with `@hash` references in code and notes, and a note in
  `archive/README.md`. Header reading and tokeniser are own code after a
  description, as `shared/xtra` already is.
* Porting AB3's libraries to C is a later, separate step; then the
  license questions of the third-party parts apply (McMinn's gtlib,
  Elmore/Lotan/wzlib commands, ZX0 under zlib, …).

## Decisions (2026-10-31)

1. Pinned state: AmiBlitz3 v3.14.0 (`58a11658`).
2. Form: `blitz2-ab3` with BB2 and AB3 mode beside an unchanged
   `blitz2`.
3. Detection: AB3 by the `; XTRA` header, the name `*.ab3`, an AB3
   `.xtra` of a tokenised source, or an option; anything else is BB2.
4. Entry point: AB3-compatible CLI options (`-s`, `-e`, `-r`, `-d`) for
   `blitz2-ab3`; TED stays BB2-only.
5. Target: functional equality (same compile result and output,
   G1–G7); byte-equal executables (G8) only if needed.
6. No runtime debugger in AB3 mode for now.
7. Mixed includes: a tokenised include of the other mode is rejected;
   conversion by name only when needed (§1).
8. Order: spike, G1–G5, then G7 (68020), then G6 (FPU).

## The command line (G1, 2026-11-01)

```
blitz2-ab3 -s SOURCE -e EXE [-r] [-mode ab3|bb2]
```

The option names are those of AmiBlitz3's CLI mode (its help text in
v3.14.0's compiler); `-s`/`-source`, `-e`/`-exe`, `-r`/`-release` and
`-h`/`-help` are supported, `-mode` is this repository's. AmiBlitz3's
other options (`-d`/`-debug`, `-run`, `-dump`, `-setcom`, `-setdbg`,
`-strbufsize`, `-stacksize`, `-maxerrors`, `-1`/`-1pass`, `-dform`,
`-PED`, `-save`, `-v`/`-verbose`) are refused. `blitz2-ab3` only
compiles: without `-s` (also from the Workbench) it prints "no source
given (-s)" and its usage and ends with 20; the editor is started with
`blitz2`. Return codes: 0 compiled (or `-h`), 5 compiled with
warnings (AmigaDOS `RETURN_WARN`, change `compiler-warnings`), 10
compile error (also a missing library file or resident of AB3 mode),
20 argument or set-up error (assumption, AmiBlitz3's own
are not documented).

How it works (`shared/ab3job`, `programs/blitz2/src/ab3main.c`,
`ab3inc.c`, `climain.c`, `clirun.c` and `ab3cli.c`): `blitz2-ab3` parses
the arguments, reads the source and its companion `.xtra` and decides
the mode (`xtra_mode`, §1) before it loads anything; then the compiler
starts as for the editor, with the run of the job as its editor: a
headless editor linked into the program (the services of
`shared/edstub` without a screen) with TED's core. The run loads the
source as TED does (a text source tokenised
with the token list of the program's mode; in AB3 mode, since G2, with
AmiBlitz3's tokeniser, below), hands the compiler the
options (AmiBlitz3's embedded header as a Blitz 2 `.xtra` image, else
the companion `.xtra`, else the compiler's own; `-r` switches runtime
error checking, the debugger and debug information off), compiles with
CREATE EXECUTABLE and prints errors as `FILE:LINE: MESSAGE`.

Includes: blitz2 only reads tokenised includes (`readinc`, design D4 of
the change). In a command line run an include of text is therefore
tokenised by the run first – the mode's way of loading a source, with
the program's token list – and `readinc` reads those lines. Whether an include is text:
in BB2 mode by its contents, in AB3 mode since G2 by its name (below,
"Includes of AB3 mode"). A tokenised include of the
other mode is refused ("Include of another mode: NAME"). A compile error
inside an include is printed with the include's name and line
(`INC:LINE: MESSAGE`): `blitz2-ab3` counts the lines `readinc` takes of
every open include and places the first error of the compile at the
innermost include that has a line read (an error of opening an include,
or of its mode, at the `INCLUDE` line outside); the run prints that
place (job fields `errline`/`errfile`).

Limits of G1, found on the way:
* Relative names (source, executable, includes, residents with a path)
  are relative to the shell's current directory.
* The `Max NAME` lines of the embedded header are not used (a Blitz 2
  `.xtra` names the library by number; mapping needs the libraries):
  the compiler's maximums apply.
* A companion `.xtra` in AmiBlitz3's binary format (15 switch words,
  `xtra_is_ab3_xtra`) only gives the mode: `blitz2-ab3` does not use its
  options and prints `NAME.xtra: AmiBlitz3's format, its options are not
  used`; the compiler's own options apply (with `-r` as above). Handed
  to `loadxtra` its buffer sizes would be read 2 bytes late (16384 →
  `$40000000`), and no loader for it is written: AmiBlitz3 drops loading
  tokenised sources (`docs/formats.md` §7; `ab3_cli` cases `ab3xtra_tok`,
  `ab3xtra_tok_r`).
* A text line longer than TED's 128 characters is split as TED splits
  it; names that contain a command name are tokenised inside (`show2{`
  becomes `Show` + `2{`), as in TED and AmiBlitz3's tokenised sources.
  (BB2 mode only since G2: in AB3 mode the text is tokenised by
  AmiBlitz3's rules, below.)
* `PROGDIR:` needs Kickstart 2.0; the editor session runs on 1.3 as
  `blitz2`. The `.xtra` image goes to the compiler through a temporary
  file in `T:` (else `RAM:`).
* The line of an error in an include of text counts the lines as TED
  loads them (BB2 mode): after a line TED splits (longer than 128 characters) the
  number is one too high. Of more than 16 nested includes, an error in a
  deeper one is placed at the 16th.

Tests (`tests/ab3/CMakeLists.txt`, label `emulator`, skipped without
Amiberry or the fetched AmiBlitz3 files): `ab3_cli` compiles the cases
of `tests/ab3/cli/` with `blitz2-ab3 -s … -e …` in sessions of at most
`AB3_CLI_BLOCK` cases, the tests `ab3_cli_1` … `ab3_cli_N` (blocks:
`tests/README.md`, "Original material and presets"; `tests/ab3/cli.cmake`:
`blitz2:`, four `Blitz3:` trees - the full one, one without `csLibs`,
one without `baseLibs`, one with a userlib of number 152 replacing
`baseLibs`' freqlib - or no `Blitz3:` assign), runs each program through
`reqtrap` and compares
the compiler's console output, its return code, the program's output and
return code with `NAME.expect` (`results match`, `tools/results`: literal lines, `~`/`+`
patterns for memory sizes, timing and the system's language). The cases:
AmiBlitz3's ten test programs of the spike (`memoryleak_test` with its
`OPTIMIZE 13` line since G2) and the ten G2 makes compile (below), `^`
(library 44), header residents with and without a
path, includes of text in both modes, the userlib, and the errors - a
missing BigLib (`csLibs`; `baseLibs` and no `Blitz3:` assign, #1210), a
missing resident, tokenised includes of the other mode (both ways), `-d`, a syntax error, errors in an include of text and in a
tokenised one. `ab3_cli_ref` compiles the AB3 cases with AmiBlitz3
v3.14.0's own compiler (`Blitz3:Amiblitz3 -s … -e …`, CLI mode, the
fetched binary; no further setup) and compares the programs' outputs with
the same expect files, or with `NAME.ref.expect` where AmiBlitz3 differs
(below). `ab3_cli_broken`/`ab3_cli_ref_broken`: a wrong expect file must
fail. The run-output cases are tests of the BASIC test model in
`tests/ab3/model/` (change `ab3-test-model`, `tests/README.md`, "Tests of
AB3 mode"): the test `ab3_FILE__CASE` with the old case name, on
blitz2-ab3 and (`ab3_FILE__CASE_oracle`) on AmiBlitz3's compiler, whose
difference is a deviation naming its row below (`variant`); a case name
in a row below is such a test where it is no `ab3_cli` case any more.

## Structure: the core and its extension points (2026-11-01)

`blitz2` and `blitz2-ab3` are two programs built from one core (change
`blitz2-ab3-extension-points`): the chunk files of `programs/blitz2/src`
(the translation of blitz2.s: `main.c`, `compile.c`, `stmts.c`,
`asmlibs.c`, `parse.c`, `eval.c`, `libcall.c`, `tokens1.c`,
`tokens2.c`, `data.c`, each with its header, `blitz2.h`, `structs.h`,
the token list `toklist.h` with `tokimg.h` and `tokcode.h`) and the glue (`glue.c`,
`glue_direct.c`, `glue.h`) are compiled **once**, without any define,
as the CMake object library `blitz2_core`, and both programs link it. Where AB3 mode
differs, the chunk code calls an **extension point**: a plain function
(or reads an object) declared in `ext.h`. Each program links one
implementation:

| Program | Implementation of `ext.h` | |
|---|---|---|
| `blitz2` | `ext_bb2.c` | BB2 only: every point handles nothing, the data are BB2's (no logic) |
| `blitz2-ab3` | `ab3main.c` | the command line and the return code of a command line run |
| | `ab3cli.c` | AB3 mode in the run of a command line (`clirun.c`): the main source, the options of the embedded header, includes of text |
| | `ab3libs.c` | AmiBlitz3's BigLibs and flat userlibs directory |
| | `ab3res.c` | AmiBlitz3's residents directory, the set-up errors of a compile |
| | `ab3inc.c` | the mode of a tokenised include, includes of text, the place of an error |
| | `ab3tok.c` | the mode (`progmode`), AmiBlitz3's token list, the library of `^`, its tokens not compiled yet |
| | `ab3syn.c` | AmiBlitz3's syntax rules (new syntax, `@@`, global `SHARED`, the one-line `If` in macro lines, ...) |
| | `ab3sect.c` | the sections `BSS` and `Chip`: their hunks in `savefile` |
| | `ab3dir.c` | AmiBlitz3's directives (`OPTIMIZE`, `SYNTAX`, `RunErrsOff`/`LastRunErrsMode`; change `ab3-mode-g2`) |
| | `ab3proc.c` | AmiBlitz3's procedures (optional parameters, up to ten parameters, `FAST`, NewType return types; change `ab3-mode-g4`) |
| | `ab3.h` | the state the AB3 modules share (not for the chunk files) |
| | `shared/xtra`, `shared/ab3job` | the mode of a source, the arguments and the job of a command line run |

The points (`ext.h`): `ext_makelibs`, `ext_loadlibs`,
`ext_loaduserlibs`, `ext_freelibs` (libraries), `ext_resbegin`,
`ext_loadres` (residents), `ext_compilestart` (the start of a compile),
`ext_incdevice`, `ext_incname`, `ext_xinclude`, `ext_incopen`, `ext_readinc`,
`ext_incline`, `ext_incdone` (includes),
`ext_errpos` (a compile error), `ext_newtoken` (a built-in token),
`ext_passstart`, `ext_passend` (a pass), `ext_token` (a statement
token of AB3 mode), `ext_newsyntax` (AmiBlitz3's new syntax),
`ext_macargs`, `ext_namelabel`, `ext_dotlabel`, `ext_stmtprefix`,
`ext_comment`, `ext_letter`, `ext_shared`, `ext_sharedvar`,
`ext_nextline`, `ext_cnifstart`, `ext_cnifend`, `ext_asmshortbra`, `ext_constant`,
`ext_macrodef`, `ext_macrotoken`, `ext_macrolineend`
(AmiBlitz3's syntax rules), `ext_funcstmt` (a `Function` called as a
statement, change `ab3-function-statement`), `ext_procrettype`,
`ext_procfast`, `ext_procdef`, `ext_procoptional`, `ext_procmax`,
`ext_procparam`, `ext_procentry`, `ext_procstackbytes`,
`ext_procclrloc`, `ext_procstatics`, `ext_proctype`, `ext_procnoargs`,
`ext_procargs`, `ext_procdefaults`, `ext_strpointer`
(procedures, change `ab3-mode-g4`), `ext_savefile` (the
executable),
`ext_cmdline`, `ext_editor`, `ext_editorarg`, `ext_result` (command
line and editor); the data of the mode `ext_toklist` (asm `tokens`) and
`ext_mathq` (asm `mathq`). A point that stands for a part of a chunk
function returns whether it handled the case; the BB2 code stays in the
chunk file (`if (ext_loadres(res)) … else` blitz2's way), so an
implementation that handles nothing gives blitz2's results.

**Rule for G2 and later:** new AB3 behaviour is added behind an
extension point – declared in `ext.h`, its BB2 answer in `ext_bb2.h`
(nothing handled), its AB3 code in an `ab3*.c` module – not in the
chunk files; a chunk file does not ask for the mode (`progmode` is AB3
state), it calls a point named after the behaviour (e.g.
`if (ext_newsyntax()) …` for a parser branch). The chunk files keep
every BB2 behaviour and stay translations of blitz2.s. No source of
`programs/blitz2/src` except `ext.h` may contain `BLITZ2_AB3`: `ext.h`
uses it to choose the form of the AB3-specific points (out of line, or
BB2's bodies from `ext_bb2.h` as static inline functions while AB3 mode
is off); the link of the programs checks it
(`programs/blitz2/checkcore.cmake`; ctest `blitz2_checkcore_broken`,
`blitz2_checkcore_broken_extbb2`).
`blitz2` itself may change with such a rework, its results may not
(CLAUDE.md, rule of 2026-11-01): the executables it writes for the
corpus, the bug-orig tests and the CD's sources stay byte-identical.

## AB3 mode's tokeniser (G2, 2026-11-01)

In AB3 mode `blitz2-ab3` tokenises a text main source and the includes of
text with `shared/tokenizer` (change `ab3-mode-g2`, design D2/D3), which
follows AmiBlitz3 v3.14.0's `preproc_Tokenize`
(`Shared/preprocessor.include.ab3:358` at `@58a11658`), with the token
list blitz2-ab3 hands its editor (its own tokens, then the libraries'; a
name given twice keeps its first token):

* names match byte for byte: `execbase`, `nprint`, `if` stay names;
* only a whole word that starts with a letter is looked up, and only if
  it starts at the line start or after a space, an operator, a bracket,
  `:`, `,`, `;`, `"` or a control character - never directly after `.`,
  `\`, `#`, `$`, `'`, `@`, `_`, a digit or a letter (`show2{`, `sub1`,
  `\Width`, `#MAX`, `.ExecBase` stay as they are);
* at a `$` `name$` is looked up first, then `name`; a word is looked up
  when a character that is not a letter, digit, `_` (or a `$`/`#` that
  belongs to no token) ends it - a word at the very end of the file
  (no line end behind it) is not looked up, as in AmiBlitz3;
* strings and comments are copied unchanged, except a TAB (a space);
  outside them a TAB becomes a space, CR, DEL and the other control
  characters are dropped, a byte from 128 becomes `?`; LF and a 0 byte
  end a line;
* the main source: its embedded header (to the line that reads `/XTRA`,
  AmiBlitz3's `ParseAB3Header`; not for `.ab2`) is skipped - here as
  empty lines, so that the line numbers of errors stay the file's - and
  a line longer than 250 characters is cut there (`LoadSource`; in
  AmiBlitz3 such a line also ends the source, below);
* an include of text: its header (AmiBlitz3's `SkipXtraHeader`: leading
  lines with a `;` up to a `/XTRA`, `/xtra` or `/Xtra`) skipped, as empty
  lines; no line cut.

A tokenised source and BB2 mode keep TED's way of loading (TED's own
tokeniser stays for TED, a later change).

**Latin-1 in strings and comments** (#1018, change `literal-characters`, spec
`ab3-compat/strings`): `blitz2-ab3` tokenises with the rule set
`TOKENIZER_RULES_AB3_LIT` (`shared/tokenizer/tokenizer.h`;
`programs/blitz2/src/ab3cli.c`, `ab3_tokenizer`): AmiBlitz3's rules, and
inside a string or a comment every byte from `$80`, the umlauts too, is
stored as the literal character `$90 cc` (`docs/formats.md` §3.2), not as
TED's codes 26-31, which AB3's `gs` maps to other characters (ä and ö
swapped, §4.1 there). blitz2-ab3's string readers take the pair's low
byte (`litstring`, `programs/blitz2/src/eval.c`), and a character
literal `@"é"` counts it as one byte (`ext_element`,
`programs/blitz2/src/ab3chr.c`), so the compiled bytes are those
AmiBlitz3 gives (`latin1_string` in `tests/ab3/model/str-opt4.test.bas`). The 250
characters of a main-source line count a pair as the one byte AmiBlitz3
keeps, and the line keeps at most 250 bytes (`tokenizer_ab3_mainline_lit`;
the editor's line length is a byte, so a long line with many such
characters keeps fewer of them than AmiBlitz3). Measured before
(task 1.4 of the change): the old loader copied the raw bytes, and the
compiler took a byte from `$80` and the byte behind it for one token:
`"Größe"` compiled to `Gr`, `$DF`, `e` (ö lost), and `"äÄýþÿ"` ended
the compile with "No Terminating Quote" (`ÿ` took the closing quote).
`bbsrc ab3` keeps the rules `TOKENIZER_RULES_AB3` (AmiBlitz3's own
`-save` output, `ab3_tokenise`). A literal character outside a string
(only in a tokenised source) is "Token Not Found : $10E9." in AB3 mode:
AmiBlitz3's libraries have no library 33 (`tests/ab3/cli/latin1_stray.bas`).

`ab3_tokenise` (label `emulator`, `tests/ab3/tokenise.cmake`) checks the
tokens: AmiBlitz3 v3.14.0 loads each source in CLI mode and writes its
lines (`-save NAME.bb2`), `bbsrc ab3-cmp` loads it with `shared/tokenizer`
and AB3 mode's token list, and the lines must be equal - for AmiBlitz3's
test programs, the `.ab3` sources of `tests/ab3/cli/` and the edge cases
of `tests/ab3/tokens/`. `ab3_tokenise_broken`: with another token for
`NPrint` it must fail.

## Includes of AB3 mode (G2, 2026-11-01)

In AB3 mode an `INCLUDE`/`XINCLUDE` is found and judged as AmiBlitz3
v3.14.0 does it (change `ab3-mode-g2`, design D4; `ab3inc.c` behind
`ext_incname` and `ext_xinclude`, the name rules in `shared/tokenizer`;
`AmiBlitz3.ab3` at `@58a11658`):

* the name is the `INCDIR` string followed by the name (`makeiname`),
  also for a name with a device (`ext_incdevice`; BB2 mode uses such a
  name without the `INCDIR` string, #341), searched (`check_incdir`, 25836) in `Blitz3:Sourcecodes/Includes`
  (AmiBlitz3's default includes directory, `config\path_includes`), the
  main source's directory, the directory of the innermost open include,
  and `Blitz3:Sourcecodes/Includes` with the name's file part - joined
  with `AddPart`, so a name with a device is taken as it is;
* at each place the name as given, then its extension replaced by
  `.ab3`, `.ab2`, `.bb2`, then these behind the old extension
  (`ab3_GetIncludeLock`, 25796: `mylib` → `mylib.ab3`, `dos.include` →
  `dos.include.ab3`); the found file's full name (`NameFromLock`, e.g.
  `TEST:src/lib.ab3`) is the include's name from then on, also in
  messages;
* by the last three characters of that name, case-sensitively
  (`processInclude`, 20754): `ab3`, `AB3`, `ab2` are tokenised as text
  (by `blitz2-ab3`, AmiBlitz3's tokeniser), `bb2` and `.bb` are read as
  tokenised - a text file of such a name is one comment "line" -, any
  other name stops the compile with "You can only include tokenized
  files (.bb2 |.bb)" (also when no such file is there; a name like
  `defs.h` is refused unless `defs.ab3` or another fallback exists);
  a tokenised include still gets the check of its mode (its companion
  `.xtra`, G1);
* `XINCLUDE` skips a file whose file part was included with `XINCLUDE`
  before (`do_xinclude`, 20615): `XINCLUDE "lib"` after `XINCLUDE
  "lib.ab3"` is skipped; `INCLUDE` of a file that is open (an include of
  itself) is "Already Included", one after the other is compiled each
  time - as in AmiBlitz3 (`findinclude` looks at the open includes) and
  BB2.

The include depth (the includes open now: 0 in the main source) is
`ab3_incdepth()` of `ab3.h`. AmiBlitz3's constants of the include
mechanism (`ab3syn.c`, points `ext_constant` in fetchconst and
`ext_cnifstart`/`ext_cnifend` in docnif): `#__include` is 1 while an
include is open, 0 in the main source (also after the last include);
`#__debug` is the core's, as in BB2 mode (`docs/blitz2/extensions.md`,
"#__debug"; change `debug-constant`): −1 with runtime error checking, 0
without, AmiBlitz3's `debugmode` (`AmiBlitz3.ab3` 3422-3443: added to
the constant list before the source, so a defined-test finds it and a
source's own `#__debug=…` replaces it; a resident's, as `all.res` has
one, gets the value at the start of every compile). Cases
`debugconst_on`, `debugconst_off`, `debugconst_r` (`-r`), `debugconst_res`,
`debugconst_res_r` (`all.res`); in `ab3_cli_ref` `debugconst_off` as ours,
`debugconst_on` and `debugconst_res` with AmiBlitz3's 0 ("Differences"). An `@`
right behind `CNIF` makes every `#name` of that
condition a "defined?" test giving 1 or 0, without "Constant Not Found"
(`CNIF @#mylib_include=0`, the include guard of AmiBlitz3's includes);
an `@` elsewhere in a condition is "Illegal Constant Expression", as in
AmiBlitz3 (`AmiBlitz3.ab3` 10677-10691, 15400-15412). Cases `incguard`,
`cnifdef`, `cnifat_err`, also in `ab3_cli_ref`.

`ab3_cli` cases: `incfallback` (the fallback), `increfuse` (a refused
name), `inctok_ab3` (a `.bb2` with AmiBlitz3's `.xtra` read as
tokenised), `incxtwice`, `incitwice` (repeated includes),
`inctext_bbname` (a text `.bb` read as tokenised), all also in
`ab3_cli_ref` with AmiBlitz3's results.

## Strings: escapes and character literals (G3, 2026-11-04)

Change `ab3-mode-g3`, spec `ab3-compat/strings`. The rules are those of
AmiBlitz3's Compiler-Spec (`AmiBlitz/AmiBlitz3` `Docs/Compiler-Spec/04-lexical.md`
§4.5, compiler source at `f0414b11`): AmiBlitz3's rules are taken
over, and what is a bug of its own is implemented as intended (user
decisions 2026-11-04). Each such deviation is a row tagged G3 in
"Differences" below, with its `ab3_cli_ref` case and `.ref.expect`.

* Escapes in string literals of run-time expressions, in AB3 mode with
  new syntax (`OPTIMIZE` bit 4) only (extension point `ext_strescape`,
  `ab3str.c`); `Data` strings and BB2 mode keep every byte as written.
  An escape starts with `\\` (a single `\` is ordinary, `\\\\` gives
  `\\`); names and hex digits are case-insensitive:
  * `\\hh` one byte, `\\N` a line feed, `\\Rddc` the byte `c` dd times
    (dd decimal, case unchanged, `00` an empty text);
  * `\\__THIS_FUNCTION` (the procedure, `GLOBAL` outside; in a macro the
    expanding procedure), `\\__THIS_INCLUDE` (the include's file name
    without path, empty in the main source), `\\__CODELINE` (counted
    from the line after the main source's embedded header; an include
    counts its lines, an include's embedded header does not, a
    `XINCLUDE` skipped as repeated counts none);
  * `\\__VER_MAJOR`, `_MINOR`, `_PATCH`, `_BUILD` from the source's
    header (`0` without one);
  * `\\__DATE__` (`mm.dd.yyyy`) and `\\__DATE_GER__` (`dd.mm.yyyy`) from
    `DateStamp` at compile time;
  * an unknown form is the compile error "Unknown Escape Sequence";
    `\\__THIS_POINTER` is refused ("Not supported").
* `Dc.b "…"` in AB3 mode, with or without new syntax (extension point
  `ext_dcbescape`): only `\\__DATE__`, `\\__DATE_GER__` and `\\__VER_*`
  are replaced, every other `\\` is copied as written; BB2 mode copies
  all (`esc_dcb`, `esc_dcb_bb2`).
* Character literals `@"…"` (extension point `ext_element`, `ab3chr.c`)
  in run-time expressions, AB3 mode with new syntax on: 1, 2 or 4
  characters give a byte, word or long in big-endian order (`@"ILBM"` is
  `$494C424D`, in memory `I L B M`); fewer characters than the target
  holds are right-aligned (`@"AB"` as a long is `$00004142`); `@""` is 0.
  More characters than the target holds, new syntax off and a constant
  expression are errors; quick and string targets give "Can't Convert
  Types"; the other `@` forms (`@#name`, `@@`) are unchanged (`chr_at`).
* Tests: `inject datestamp=YYYY-MM-DD` (`tests/bug-orig/amiga/inject.c`)
  fixes the date for the compiler and the program in `ab3_cli` and
  `ab3_cli_ref` (case options `DATESTAMP`, `RUN_DATESTAMP`); the cases
  are `esc_*` and `chr_*` in `tests/ab3/CMakeLists.txt`.

### Macros: a one-line `If` ends with its macro line

Spec `ab3-compat/macros`, design D9 of `ab3-mode-g3`. `domacro` stores a
macro body as one line (each line end a `:`), and a one-line `If … Then`
is closed only at the end of a physical line, so in Blitz Basic 2 the
rest of the body and of the calling line belong to it. BB2 mode keeps
this ("Illegaly nested Condition" before a `Wend`, case `macthen_bb2`):
not a bug, the programmer writes the `End If`; AB3 mode follows
AmiBlitz3 (#967). AmiBlitz3's `do_Macro` (`AmiBlitz3.ab3` 20833-20991 at
`@58a11658`, flag `thenmode`) ends such a macro line with `: End If`. AB3
mode does the same (extension points `ext_macrotoken`,
`ext_macrolineend` in `domacro`, `ab3syn.c`), with or without new
syntax:

* each `Then` token of a macro line counts, outside strings (comments
  are not stored); an `End If` or `EndIf` behind a `Then` closes it; at
  the line end, `:` and `End If` (the tokens `$8002 $800B`, AmiBlitz3's
  bytes) are written once for each `Then` still open, before the `:` of
  the line end. The last line of the body gets them too (the trailing
  `:` is removed as before);
* an `End If` before the `Then` (of a block `If` of earlier lines) and
  an `Else` on the line change nothing; lines joined with `@@` are one
  macro line, the `End If` goes behind the last of them;
* a caller's `If c Then !m{…}` still covers the whole expanded macro and
  the rest of the calling line;
* `@@` inside a `Macro` definition joins in an include too, also on the
  `Macro` line itself (AmiBlitz3's `do_Macro` has no include check); a
  macro call's parameters in an include keep the rule of parameter
  lists (only `,` before the `@@`);
* `@@` on an `End Macro` line (also behind the `End Macro` of a one-line
  definition) is the error "Joining lines with @@ does not work after
  End Macro" at that line: joined, the next line would belong to the
  `End Macro` line, whose rest `domacro` drops, so the line would be lost
  silently (user decision 2026-11-05; AmiBlitz3 ignores the `@@` there,
  row `join_endmacro` below).

AmiBlitz3 has one flag per line instead of a count, and only `End If`
clears it: two `Then`s get one `End If` (the outer `If` stays open), and
a line closed with `EndIf` gets a second one (an error); both are
implemented as intended (rows `macthen_two`, `macthen_endifword` below).
Cases: `macthen_*`, `join_incmacro`, `join_endmacro*` and `inc_longlong` in
`tests/ab3/CMakeLists.txt`.

### Macros: `End` at the end of a macro line

Spec `ab3-compat/macros`, design D9 of `ab3-mode-g3`. After the token
`End`, `domacro` reads the next character with `getchar3` to recognise
`End Macro` and stores anything else as a word; when the line ends
right after the `End` (also behind spaces or a `;` comment), Blitz
Basic 2 stores the line end (`80 02 00 00`) and gathers on behind the
line without `nextline`: the stored 0 cuts the expanded line, the rest
of the body is lost ("If Without End If" around a block `If`), and in an
include the next line is read twice ("Syntax Error"; #968, fixed in both
modes, case `macend_bb2`). AmiBlitz3's `do_Macro` (`AmiBlitz3.ab3`
20944-20957 at `@58a11658`) peeks behind `End` and stores only `End`
when a 0, `:` or `;` follows; its includes rely on it
(`zlib.include.ab3:223`, `prefixtree.include.ab3:165`,
`useful.include.ab3:132,138`, `autoexit.include.ab3:162`). `domacro`
does the same in both modes, with or without new syntax: after `End`
and a line end, a comment or a `:`, it stores `$8002` and backs up, so
it reads the line end or the `:` again as behind any other token; in AB3
mode a line end closes the line's `Then`s with `: End If` as above
(`If c Then End`). Cases: `macend_*` in
`tests/ab3/CMakeLists.txt`.

## Procedures (G4, 2026-11-05)

Change `ab3-mode-g4`, spec `ab3-compat/procedures`. The rules were read
from AmiBlitz3's compiler (`AmiBlitz3.ab3` at `@58a11658`: definition
`do_function2` 22030-22340, calls `handle_statement` 4417-4556,
`handle_function` 16612-16830, `fetchpees2` 8097-8466) and measured with
probes in AmiBlitz3 v3.14.0; the cases `proc_*` in
`tests/ab3/CMakeLists.txt` are those probes. AB3 mode only (`ab3proc.c`,
extension points `ext_proc*` of `ext.h`); BB2 mode keeps blitz2's
procedures (`proc_bb2_*`). AmiBlitz3 keeps the first optional parameter,
`FAST` and the return type in its bigger procedure node; `ab3proc.c`
keeps them in a side table found by the address of blitz2's node.

* **Optional parameters:** an `@` in front of a parameter makes it and
  every parameter behind it optional, also one written without `@`
  (only the first `@` counts, `proc_optfirst`), whatever `OPTIMIZE` sets
  (`proc_nonewsyntax`). The `@` is read before the parameter's name, so it
  never reaches BB2's pointer flag.
* **Defaults:** an omitted argument gets -1 for byte, word, long and a
  pointer (also a NewType pointer, `proc_optnt`), -1.0 for quick
  (`$ffff0000`) and float (FFP `$800000c1`), the empty string for a
  string (pointer -1, which AmiBlitz3's `lastring` takes for "leave
  empty"). Arguments are left out at the end only: a call that ends
  before the first optional parameter is "Not Enough Parameters", an
  empty argument in the middle or a trailing comma a "Syntax Error", more
  arguments than parameters a "Syntax Error". `name{}` gives every
  parameter its default when the first one is optional, also for seven
  to ten parameters (`proc_onlyopt*`). The code is AmiBlitz3's for
  parameters 1-6: behind the last argument `move.l #v,dN` (a string
  also `pea 0 : subq.w #4,a7`), for `name{}` `moveq #-1,dN` (quick and
  float `move.l #v,dN`; a string also two `move.l #0,-(a7)`).
* **Up to ten parameters**, an 11th is "Too many parameters"
  (`proc_eleven`). Parameters 1-6 are in d0-d5. Parameters 7-10 are
  pushed on the stack in argument order by `maineval2`'s push, as the
  arguments of a library command beyond the 6th: a word for byte and
  word (2 bytes), a long for long, quick, float and a pointer (4).
  Omitted, they are pushed as `move.w #-1,-(a7)`, `pea -1.w` or
  `move.l #v,-(a7)`. Every push is counted in `stackuse`, and the
  procedure's epilogue removes them (`afunction`/`handleproc` take its
  bytes off `stackuse` after the call). At its entry the procedure copies
  them from its frame into its locals: the slot of a parameter is at
  8 plus the sizes of all slots pushed after it (`link a4`, 4(a4) the
  return address), `move.w`/`move.l off(a4),x(a4)`, a byte from
  `off+1`. AmiBlitz3 passes them in four static longs of `staticslib`
  (`savetemp1`-`savetemp4`), which a call with seven or more parameters
  inside an argument overwrites (row `proc_nested` below).
* **String parameters** have AmiBlitz3's slot of two longs at every
  position: the length (pushed by the string expression) and below it,
  for a parameter from the 7th on, the start of the string, for one in
  d0-d5 a filler (`pea 0` behind the string's code, `sbtolong`, extension
  point `ext_strpointer`). The procedure takes the length from the higher
  long and the start from its register or, from the 7th on, from the
  lower long. An omitted string from the 7th on is `pea 0 : move.l
  #-1,-(a7)`. A string added from two others at d6 (an argument from the
  7th on, also of a library command) keeps its length: AmiBlitz3 removes
  the d6 that `getelement` saved (`add_strings`, 14334); blitz2 1.95
  adds it to the length, BB2 mode removes it too (#971, `addstrings` in
  `eval.c`).
* **`FAST`** between `Statement` or `Function[.type]` and the name (the
  text `FAST` and a space, upper case only, not a token; `FAST{…}` is a
  procedure named `FAST`, `proc_fastname`): the locals are not cleared
  at the entry (no `jsr clrloc`), they keep what the stack holds
  (`proc_fastkeep`). A `FAST` procedure that needs local memory
  (`nstatics`: local strings, also a string literal, NewType variables,
  arrays) is the error "FAST directive is not allowed if local strings
  or newtypes are used" at its end (`proc_faststr`, `proc_fastnt`).
* **NewType return type** `Function.nt`: the function returns the
  pointer as a long; its value has the type of the NewType for the
  pointer rule of the assignment (`*p.nt = mk{}`, `proc_ntret`).
  AmiBlitz3's check of the `Function Return` expression against the
  NewType is not made (G8, row `proc_ntret0` below).
* AmiBlitz3's test program `function_problem` and the includes
  `error.include.ab3` (`inc_error`) and `datetime.include.ab3`
  (`inc_datetime`) give AmiBlitz3's output; `serial_read` compiles
  (compiled only: it opens `serial.device`, case option `NORUN`).
  Not in G4: FPU parameters and defaults (G6), the `SYNTAX` checks of
  arguments, the function optimizer and an inline `Null` (G8).

## Differences to AmiBlitz3's compiler (G2+, 2026-11-01)

Found by `ab3_cli_ref` (AmiBlitz3 v3.14.0 in CLI mode on the same
machine); recorded, not changed in G1:

| Case | AmiBlitz3 v3.14.0 | blitz2-ab3 | For |
|---|---|---|---|
| `exec_data` | return code 0 after a compile error ("A unknow error happend!") | 10 (design D6) | none: ours is the documented convention |
| `nolib`, `nobase`, `noassign` (no `.ref.expect`) | a missing BigLib is a warning, `NAMELIBS [PATH] not found, none of the stored functions will be available.` (e.g. `CSLIBS [Blitz3:BlitzLibs/CsLibs] …`), and the compile goes on without its libraries: return code 0; without `baseLibs` also `Library not found: $FFFA.` and compile errors (measured 2026-11-24) | the compile stops: `SOURCE: Library file not found: Blitz3:BlitzLibs/NAME`, return code 10, no executable (spec `ab3-compat/libraries`; for `baseLibs` since #1210) | none: kept (user decision 2026-11-24, #1210) |
| text include without a final line end | its last line is lost: a last `NPrint` is not compiled, a last `INCLUDE` never done (measured 2026-11-01; guess: `read_includeline`'s scan stops before the 0 at the data end) | the last line is compiled | none: kept (silently losing code is not reproduced; user decision 2026-11-01) |
| `opt_fpu` | `OPTIMIZE 7` compiles on the reference machine (Amiberry's A1200 has a 68882, `fpu_model` of `default.uae`: `_checkfpu` finds it) and the program runs | refused: "Not supported: OPTIMIZE 2 (FPU)" (spec `ab3-compat/directives`) | G6: FPU code |
| `runerrs` | in CLI mode without its debugger (`Defaultdbug`, not fetched) the executable has no runtime error checking: the array index out of range at the end is not seen | checked: blitz2's runtime error requester | none: the runtime part of AB3 mode |
| `sect_both`, `reloc_chip`, `reloc_chip_bss`, `reloc_bss_chip` | the relocations inside the chip section (`Dc.l` to a BSS, Chip or code label) are written to the code hunk's RELOC32 lists with wrong offsets (`sect_both`: 554, `AmiBlitz3.ab3` 10060-10130 at `@58a11658`: one RELOC32 table, always for hunk 0; AmiBlitz3 issue #128, fix in PR #130, not merged on 2026-11-03): the longs stay wrong (0), and `LoadSeg` adds the hunks' addresses to instructions of the runtime's start code (`sect_both`: `movea.l -32744(a5),a1`). The program then runs code that depends on where the hunks land: its output can still be right, but it may damage memory (measured 2026-11-03: one byte of `ramlib`'s `DOSBase` in ExecBase's `ex_RamLibPrivate`, so `ramlib` crashes with 80000004 at the next library it loads from disk, the start of the next AmiBlitz3). `ab3_cli_ref` keeps these executables but does not run them (`REF_NORUN`); the cases' expect files, the output of a correct compiler, are derived from the sources (AmiBlitz3's output format from its run of `sect_both`), not from a run of AmiBlitz3 | relocated in the chip hunk's own RELOC32 block | none: ours is the correct executable |
| `tokens/longline` | a main-source line of 250 characters or more ends the source: `LoadSource` re-reads it with `PeekT(…, 10)`, which goes past the line's 0 to the end of the buffer (no LF is left after tokenising), so the following lines are dropped (`CLIModeSupport.ab3` 480-497 at `@58a11658`, measured with `-save`) | the line is cut at 250 characters, the following lines stay | none: not reproduced |
| `int_tests` | `Stop` without its debugger (CLI mode, no `Defaultdbug`) is compiled to nothing (`#stopignore`, `do_Stop`, `AmiBlitz3.ab3` 22810-22831 at `@58a11658`): the program runs on | blitz2's `Stop`: with `-r` "Debugger must be enabled for STOP" (line 92), with runtime error checking a call of debuglib's `Stop` (`$D501`), which waits for the debugger - the program hangs in a command line run. The rest of the program (`int_tests_nostop`, the `Stop` line empty) gives AmiBlitz3's output | none: BB2's `Stop` is kept in both modes (user decision 2026-11-01, change `debug-constant`); debug-only code goes into `CNIF #__debug … CEND` |
| `noend` | a program without `End` with runtime error checking ends normally | an empty requester at the end: blitz2's end code (`blitz2.s:2683 eopcode`, `moveq #3,d0 : trap #0`) without `End`, shown by AmiBlitz3's rundebuglib, which takes the code 3 as the text (the port's own rundebuglib shows "End of Program", #6; the stop itself is kept on purpose) | the runtime part of AB3 mode |
| `debugconst_on`, `debugconst_res`, `cnifdef` without `-r` | in CLI mode without its debugger (`Defaultdbug`, not fetched: "Debugging is not possible") `#__debug` is 0, also with `RuntimeDebug = 1` in the header (measured; with the debugger it would be −1, `AmiBlitz3.ab3` 3422-3443 and `do_runerrson`) | runtime error checking as the options say (the header, else the compiler's own, on): −1 (`cnifdef` therefore runs with `-r`, `debugconst_on` and `debugconst_res` have AmiBlitz3's 0 as `.ref.expect`) | none: the runtime part of AB3 mode, as `runerrs` |
| `esc_repeat` (G3) | `\\R05*` gives 6 stars, `\\R03ab` gives `AAAab` (one repeat too many, and the character in upper case) | exactly dd repeats, case unchanged: `[*****]`, `[aaab]` | none: AmiBlitz3's rule implemented as intended (user decision 2026-11-04) |
| `esc_repeat0` (G3) | `\\R00x` runs over: `[` and NUL bytes, the rest of the string is lost, the program goes on | an empty text | none: as intended |
| `esc_repeat_quote` (G3, no `.ref.expect`) | `"[\\R03"` (`\\R` before the closing quote) gives `["""` (by its rule 3 the `"` is c; not checked in its source) | "Unknown Escape Sequence": the closing quote is no character of the string | none: as intended. Not compared: AmiBlitz3's `-save` of this source makes the `-save` of a later source in the same session end in a program error (8000000A), so `ab3_tokenise` leaves it out |
| `esc_unknown` (G3) | an unknown form (`"[\\qq]abc"`): the rest of the line in upper case, the warning "detected unknown const" once per pass (`[QQ]ABC"qq]abc`) | "Unknown Escape Sequence" at the line, no executable | none: as intended |
| `esc_prefix_func`, `esc_prefix_ver` (G3) | names match by their prefix: `\\__THIS_FUNCXYZ` gives `GLOBAL` and the rest of the string is lost (`> [GLOBAL`), `\\__VER_XXXXX` gives `{unknown compiler constant}` | a name matches only in full; `\\__THIS_FUNCXYZ` and `\\__VER_XXXXX` are "Unknown Escape Sequence" (`\\__THIS_FUNCTIONXY` is `GLOBALXY`) | none: as intended |
| `esc_pointer` (G3) | `\\__THIS_POINTER` inserts a pointer into AmiBlitz3's own compile-time memory (`~*` in the run; no source uses it) | refused: "Not supported: \\__THIS_POINTER" | none: not reproduced |
| `esc_include` (G3) | `\\__THIS_INCLUDE` keeps the name of the include opened last (I-59): after an include ends, the outer include and the main source show it (`> a again [esc_include_b.ab3]`, `> main again [esc_include_b.ab3]`); in the main source before any include the empty value runs over (`[` and a NUL byte) | the file whose line has the string; after an include ends the including file counts again; empty in the main source (`[]`) | none: as intended |
| `esc_codeline_join` (G3) | `\\__CODELINE` counts lines joined with `@@` once: every string of a joined line gives the number of its first line, the lines after it count one less per joined line (`> [5] [5] [5]`, `> [8] [8]`, `> next [9]`, `> after [10]`) | the physical line numbers (`> [5] [6] [7]`, `> [10] [11]`, `> next [12]`, `> after [13]`) | none: ours is intended (user decision 2026-11-04) |
| `esc_dcb_names` (G3) | `Dc.b` compares the names in upper case only and by a prefix: `\\__ver_major` and `\\__Date_Ger__` are copied as written, `\\__VER_XXXXX` gives `{unknown compilerconstant}` (`[\\__ver_major] [\\__Date_Ger__] [{unknown compilerconstant}]`) | names in any case and in full, as in string literals: `[1] [25.10.2026] [\\__VER_XXXXX]` (a name that only begins like a known one is copied) | none: as intended |
| `chr_float` (G3) | `f.f=@"AB"` stores the long unconverted in the float (prints `0.000015`; `@"A"` prints `0`) | converted: `16706`, `65` | none: as intended |
| `chr_nospace` (G3) | `b.b=@"A"`, `w.w=@"AB"`, `f.f=@"AB"`, also a Long field `t\l=@"AB"`, written without a space after `=`: "Can't convert types" (the assignment's shortcut for `=@"`, `AmiBlitz3.ab3` 23459-23498, takes only a plain Long variable; with a space or in an expression the general reader, 15148-15201, accepts them) | the value, with or without the space: `65`, `16706` | none: as intended |
| `intrinsic_int` (change `compiler-intrinsics`) | `Int` of a Quick calls its library (`extra calls 1`) | compiled inline, no call (`extra calls 0`; spec `compiler/intrinsics`); the values are the same | none: the executable differs on purpose |
| `chr_string` (G3) | `a$=@"AB"` compiles (its reading of `@"` checks only the byte, word and quick targets) to garbage: a line of 28 NUL bytes in the measured run | "Can't Convert Types" (spec `ab3-compat/strings`) | none: as intended |
| `chr_toolong`, `chr_toolong_l`, `chr_off`, `chr_space`, `chr_quick`, `chr_const` (G3, no `.ref.expect`) | different error texts: too many characters "Too many chars for data type", new syntax off "You need 'newsyntax' mode for that", a constant expression (`#c=@"ILBM"`) "Illegal constant expression", a quick target "Can't convert types" | "Syntax Error" for the first two, "Illegal Constant Expression", "Can't Convert Types" (the spec names the errors) | none: only the `[run]` part is compared; the texts are blitz2's |
| `macthen_two` (G3) | a macro line with two `Then`s (`If a Then If b Then …`, also with one `End If` behind them) gets one `End If` at most (`thenmode` is a flag): it closes the inner `If`, the outer one stays open to the end of the expanded line, the next macro line is conditional (`0 5 0`) | one `End If` for each `Then` not closed on the line: the next macro line runs (`0 5 1`) | none: as intended (spec `ab3-compat/macros`: a one-line `If` covers only the rest of its macro line) |
| `macthen_endifword` (G3) | a macro line closed with `EndIf` (its own token, not `End If`) still gets `: End If`: "'End' condition without condition", no executable | `EndIf` closes the `Then` like `End If`: the program runs (`0 15`) | none: as intended |
| `join_op` (G2) | `@@` after an operator (not at a parameter boundary) is "Syntax error!" (without `OPTIMIZE 4` "You need 'newsyntax' mode for that"): `getelement` takes the `@` as the start of a character literal and needs a `"` (`AmiBlitz3.ab3` 15149-15157) | the next line is joined (`b.l = 1 + @@` and `2` on the next line give `3`) | none: ours is correct (user decision 2026-11-04) |
| `join_funcpar` (G2) | `, @@` in a parenthesised parameter list with a parameter still to come (`Left$("abc", @@` and `2)` on the next line): "a bracket ) is expected here" at the joined line (`fetchpees3`, `AmiBlitz3.ab3` 8298-8325: `handle_macro` after the join overwrites the `,` in D0; a repeat list such as `NPrint "a", @@` and `Str$(@@` work) | the next line is joined (`ab`) | none: ours is correct (as `join_op`) |
| `join_endmacro`, `join_endmacro1` (G3) | `@@` on an `End Macro` line is ignored: the next line is compiled as a line of its own (`after`, `m`, `end`) | the error "Joining lines with @@ does not work after End Macro", no executable | none: ours is intended (user decision 2026-11-05) |
| `proc_nested`, `proc_stack` (G4) | parameters 7-10 go through four static longs (`staticslib`'s `temp1`-`temp4`): a call with seven or more parameters inside an argument overwrites the outer call's (`p7=100 p8=100`; `<s3212>`) | on the stack: `p7=7 p8=100`, `<s3217>` | none: as intended (user decision 2026-11-04) |
| `proc_onlyopt7`, `proc_onlyopt7s`, `proc_onlyopt8` (G4) | `name{}` of a procedure whose seven or more parameters are all optional is "Syntax error!" (`AmiBlitz3.ab3` 4491) | every parameter gets its default | none: as intended (user decision 2026-11-05) |
| `proc_ntret0` (G4) | `Function Return 0` in a `Function.nt` is "Type Error: Function Returntype is diffrent to function declaration" (the expression's last variable must have the NewType, or be `Null`) | compiles; the returned type is not checked (`null`) | G8 |
| `proc_strfunc` (G4) | a Function with a string parameter from the 7th on returns a wrong result (a string Function `0`, a long Function `3` or `6` instead of 7, varying) | the right result | none: ours is correct |
| `proc_notenough` (G4, `ab3_cli` only) | a call that ends before the first optional parameter hangs the compiler (no message; `amiga_run` timeout) | "Not Enough Parameters" | none |
| `proc_*` errors (G4, no `.ref.expect`) | "Not enough parameters", "Syntax error or too many parameters" (a statement), "a bracket } is expected here" (a function), "Syntax error!" | "Not Enough Parameters", "Syntax Error"; the `FAST` error with AmiBlitz3's first line of text | none: only the `[run]` part is compared; the texts are blitz2's |
| comparisons (`compiler-quick-compare`, #1177; the expression matrix's AB3 tests `*-fix1177-*` with deviations, `tests/ab3/model/exprmatrix/`) | the original's rule: the type an expression is wanted in reaches both operands of a comparison, `r.l=(q>1)` is 0 for `q=1.5`, `If q>l` and `If l<q` differ, a Long against a Quick keeps its low word, two Longs under a Float or Quick destination can compare as equal (the same code as blitz2.s, measured with v3.14.0 in the issue) | the port's fix, the same in both modes (one core): the operands are compared with their own values, a Long against a Quick exactly; a compound left operand typed by its own operands too (#1183, `compiler-compare-compound-left`, the operand typing of #1216, the row below) | none: ours is the fix of an original bug |
| Quick arithmetic under a Long type so far (`compiler-quick-long-arith`, #1178; the expression matrix's bug-orig tests `compiler-expr-1178-*`, `fixed-orig = 1178`; the AB3 case `quick_long_arith`) | the original's rule: a Quick fetched under a Long type so far is cut to a whole number at once, `r.l=q*2` is 2 for `q=1.5`, `r.l=l-q` 9 for `l=10` (the same code as blitz2.s) | the port's fix, the same in both modes (one core): the operation takes the fraction and rounds where the value is taken (+ - * down, / towards zero, `docs/blitz2/expression-types.md`; a chain is computed exactly since #1216, the row below); `l*q`, `q*p` and `l/q` call the port's internal library compilerlib (library 64030), which blitz2-ab3 brings itself in AB3 mode too: AmiBlitz3 v3.14.0's lmullib and ldivlib have other routines at `$CA02`/`$CB02` (68020 `MULS.L`/`DIVS.L`), which the port does not use | none: ours is the fix of an original bug |
| the type of an operation by its operands and the wanted type (`compiler-operand-order`, `compiler-operand-order-print`, #1216, with #1183; the expression matrix's bug-orig tests `compiler-expr-1216-*`, `fixed-orig = 1216`; the AB3 cases `byte_fraction_bitop` and the expression matrix's `print-A-fix234-01`, `print-B-fix234-01` with `.ref.expect`) | the original's rule: one type so far from left to right, so the type of an operation depends on its place (`NPrint 1+1+1+q` 4, `NPrint q+1+1+1` 4.5; the same code as blitz2.s) | the port's fix, the same in both modes (one core): the operand typing, every operation typed by its own operands and the wanted type, a Quick with a Long or under a wanted Long in 48.16 by compilerlib's routines (library 64030, which blitz2-ab3 brings itself in AB3 mode too), `Mod` with a fraction exact, the bit operators on the whole part of a constant with a point (`rb.b=1.5 AND vb` 0 for `vb=2`, AmiBlitz3 "Illegal operator for this type"), a constant with a point as a shift count refused (`docs/blitz2/expression-types.md`, "The operand typing"); `NPrint vq/vl` with `vq=1.5`, `vl=100000` prints 0 with AmiBlitz3's printlib (the 16.16 value 0 of the exact quotient; AmiBlitz3 prints `-.`, its value of the old rule) | none: ours is the fix of an original bug |
| a later array index (`compiler-array-later-index`, #1179; the expression matrix's bug-orig tests `compiler-expr-1179-*`, `fixed-orig = 1179`; measured with `ab3_cli_ref`'s compiler, the test as it is and with `OPTIMIZE 1`) | without `OPTIMIZE 1` the original's rule (`arrevalchk` 13054-13076): a Word evaluation without runtime error checking, the same 21 values as blitz2 1.95 (`g(1,y*200/2)` 52768, `g(1,q ASL 4)` 24); with `OPTIMIZE 1` a Long evaluation with the original's cut of a Quick at fetch (#1178 not fixed there: `g(1,y*200/2)` 20000, `g(1,q ASL 4)` 16, but `c(1,q*10,5)` reads element 10 and `g(1,q*2+w+wb)` 9) and the whole Long as the index (`g(1,l4*2)` 80000) | the port's fix, the same in both modes (one core; the user's decision of 2026-11-22, "Beide Modi"): every index a Long by #1178's rules (`g(1,y*200/2)` 20000, `c(1,q*10,5)` element 15), the low word without runtime error checking (`g(1,l4*2)` 14464), a Word `*` or `/` inline | none: ours is the fix of an original bug |
| a comparison as the right operand of an operator (`compiler-compare-right-operand`, `compiler-compare-right-operand-refused`, #1182; no `tests/ab3` case, measured with `ab3_cli_ref`'s compiler, the two tests as they are) | the original's rule: the left operand is converted down to Word before the operation (the same values as blitz2 1.95 in all 44 cases): `rl.l=lw AND (l1=l1)` 1 for `lw=65537`, `rl.l=lb+(l1=l1)` -31073 for `lb=100000`, `rf.f=fh+(l1=l1)` -1 for `fh=0.5`, `If $10000 AND (l1=l1)` false; `rf.f=fh AND (l1=l1)` compiles and gives 0 | the port's fix, the same in both modes (one core; the user's decision of 2026-11-22, "Beide Modi"): the boolean is converted up to the left operand's type (65537, 99999, -0.5, true); a Float left of `AND`, `OR`, `EOR` or a shift is "Illegal Operator for Type"; since #1209 `If qh OR (l1<>l1)` is false for `qh=0.5` again (the row below) | none: ours is the fix of an original bug |
| `NOT`, `AND`, `OR` and `EOR` under a Quick type so far (`compiler-quick-bit-operators`, #1209; the expression matrix's bug-orig tests `compiler-expr-1209-*`, `fixed-orig = 1209`; the AB3 case `ab3_not` of `tests/ab3/model/expr-tsr-ab3`) | the original's rule: the Long operation on the 16.16 value, the fraction bits included (`h=True : h=NOT h` 0.9999847, `NOT 3` -3.0000153, `1.5 OR 2.5` 3.5): the same values as blitz2 1.95 in the 266 cells of the expression matrix that the fix changes (AmiBlitz3's measurement, `measured.tsv` has no row of them) | the port's fix, the same in both modes (one core): a Quick operand on its whole part, the fraction bits dropped, the result a Quick (`clr.w` after the operation: 0, -4, 3); the shifts unchanged (`docs/blitz2/expression-types.md`, "Bit operators under a Quick type so far") | none: ours is the fix of an original bug |
| a Byte `AND`, `OR` and `EOR` of operands of different sign, widened (`byte_bitop_stale`, #1218 and #1217; `tests/ab3/model/byte-bitop-stale.test.toml`; no expression matrix test) | the original's rule: the byte operation keeps bits 8-15 of its left operand (`-2 AND 0` is `$FF00`, `3 OR -2` is `$00FF`), which a later widening takes as part of the value: `If (mb AND zb)=zw`, `If (mb AND zb)+zw=0`, `If (tb OR mb)=mw`, `If (ob EOR mb)=mw` with Byte variables are false (measured with v3.14.0; the constant forms and a bit operation in the right operand of a comparison are right there) | the port's fix, the same in both modes (one core): the Word operation, the same size, no stale byte: the four conditions are true | none: ours is the fix of an original bug |
| Float conditions (`compiler-float-condition`, #1187; the expression matrix's cases `if-A-fix1187-*`, `if-B-fix1187-*` with `.ref.expect`) | `If`, `While` and `Until` on a Float value call mathffp SPTst, which tests d1, without copying the value from d0 into it: the branch follows what the code before left in d1 (`If f` false for `f=1.5` after `x=a+b` with `b=0`, `If f+z` tests `z`); the same code as blitz2.s, measured with v3.14.0 in the analysis of the issue | the port's fix, the same in both modes (one core): `move.l d0,d1` before the call, the condition is true when the value is not 0 | none: ours is the fix of an original bug |
| array sizes and indexes above 65535 (no `tests/ab3` case; measured for #1179 with `ab3_cli_ref`'s compiler, each program as it is and with `OPTIMIZE 1`) | three defects, none reported at run time. (1) `Dim` multiplies a count below 65535 with `mulu.w`, which takes only the low word of the size so far (`multiplycode`, `AmiBlitz3.ab3` 24314-24320 at `@58a11658`; its `arrchk` and `arrmult` are commented out, 24199-24202): `Dim a.l(65534,2)` gets 196596 instead of 786420 bytes, `Dim a.l(300,300,3)` 138896 instead of 1449616, `Dim a.b(300,300,3)` 100260 instead of 362404, `Dim a.l(70000,2)` 53580 instead of 840012; elements behind the block are written. (2) A first index of an element size that is not a power of two is multiplied with `mulu.w` (`muld1`, 17848-17903; 17887 jumps over the `mulu.l` variant, 17901) and its `cmpi.l #65536` check is commented out (12026): the index wraps at 65536, `Dim a.s6(70000)`: `a(65536)=x` overwrites `a(0)`, `a.s12(70000)`: offset 0 instead of 786432. (3) A later index without `OPTIMIZE 1` is BB2's low-word code (`arrevalchk` 13054-13076, `makelmul` 11874-11941): `Dim a.l(10,70000)`: `a(5,65536)` is `a(5,0)`. With `OPTIMIZE 1` it is a Long (`mulu.l`, 11849-11871, 12064-12069) and right above 65535, but a Word variable with bit 15 set is negative there (`a(5,iw)`, `iw`=32768: offset -1441772 instead of 1441812). One dimension with a power-of-two element size works to at least 70000 | blitz2's code, the same in both modes (one core; AB3 mode itself not run for this): a dimension has at most 65535 elements (highest index 65534), `Dim` above it is silently too small without runtime error checking and "Array Dimension out of Range" with it; a size or index of a valid dimension is never wrapped, every index is evaluated as a Long (#1179, the row above) (`docs/blitz2/expression-types.md`, "Array size and index limits") | none: AmiBlitz3's own defects, not reproduced; upstream is `AmiBlitz/AmiBlitz3` |
| a constant with a fraction under a Byte type so far (`compiler-byte-fraction-const`, #1188; the expression matrix's bug-orig tests `compiler-expr-1188-*`, `fixed-orig = 1188`; the AB3 cases `byte_fraction_const`, `byte_fraction_bitop`, `byte_fraction_whole`) | keeps the fraction, as the port: `rb.b=(1.5*vb)` 3 for `vb=2`, `rb=1.5 + vq` 3, `NPrint vb + 1.5` 4.5; a bit operator or shift with it is refused; a whole-valued constant with a point is a Float as well (as under a Word type so far): `rb.b=vb AND 2.0` is "Illegal operator for this type", `Data.b 1.5` "Bad data" | the port's fix, the same in both modes (one core; the user's decision of 2026-11-22, "Beide Modi"): a constant with a non-zero fraction is a Float (`rb.b=(1.5*vb)` 3; since #1216 a bit operator takes its whole part, `rb.b=1.5 AND vb` 0, the row above); a whole-valued constant with a point or an exponent stays the whole number (`rb.b=vb AND 2.0` 2) and `Data.b 1.5` is 1, as in the original (`byte_fraction_whole.ref.expect`) | none: ours keeps the original's results where the value is whole (design decisions 2 and 3 of `byte-fraction-constant`) |
| `^` with a negative base (`compiler-pow-negative-base`, #1189; the expression matrix's bug-orig tests `compiler-expr-1189-*`, `fixed-orig = 1189`; the AB3 case `pow_negative_base`) | drops the sign of a negative base, as the original: `vf^3` 15.62499 for `vf=-2.5`, `rl.l=vf^nw` 15, `vm^-1` .5 for `vm=-2` (library 44's power, measured with `ab3_cli_ref`'s compiler) | AB3 mode keeps AmiBlitz3's value: `^` is a call of AmiBlitz3's library 44 (`mathq`), and the fix is in BB2 mode's library 192 (`mathtranslib`; the user's decision of 2026-11-22, "P1 Library 192"), so AB3 mode gives the same as AmiBlitz3 and BB2 mode -15.62499, -15, -.5 | none: AmiBlitz3's library 44; upstream is `AmiBlitz/AmiBlitz3` |
| the expression matrix: `If` on a sum, difference, product or quotient of a whole-number constant and a fraction constant (`If 3 + 1.5`, `If 1000 * 1.5`, `If 1.5 - 100000`; 27 measured cells; not in the `tests/ab3` cases) | keeps the fraction (as the fix of #1188), folds the constants to a Float and tests it in d1 (#1187) without loading it there: the result is what the line before left in d1, F in the measurement, T for `If 3 / 1.5` in its corpus source (so these cells, and every `If` on folded constants with a fraction, are left out of the `.ab3` sources: 22 cells) | 1.95 cuts the fraction under the constant's type and tests a whole number, the port with the fix of #1187 tests the value: T (also after the fix of #1188: the value is not 0) | none: AmiBlitz3's #1187 |
| the expression matrix: the CD's library bug #234 (`Print` of a Quick that rounds to 0 gives `-.`) (cases `print-*-fix234-01`, no `.ref.expect`) | the CD's value (`-.`) | the same: AB3 mode links AmiBlitz3's libraries, which have the bug (BB2 mode's C libraries fix it; the cases' expectation is the port with the CD's libraries) | none: AmiBlitz3's libraries |
| the expression matrix: cells AmiBlitz3 refuses that 1.95 compiles (546; left out of the `.ab3` sources, `tests/corpus/tests-exprmatrix/measured.tsv`) | "Illegal operator for this type": `AND OR EOR NOT` and the shifts with a fraction constant under a Byte type so far (`rb=1.5 LSL nb`, `NPrint vb AND 1.5`: 170 cells of `db` and `Print`, as under a Word type: the fraction stays a Float), and in an `If` condition 376 cells: bit operators and shifts of whole numbers and Quicks (`If vw AND vw`, `If 3 LSL nb`), unary minus and `NOT` of a variable (`If -vb`, `If NOT vl`) | the `db` and `Print` cells compile since the fix of #1216 (the whole part of the constant; the shifts with a fraction constant as the count refused); the `If` cells compiled, the original's rules | none: the `If` cells are AmiBlitz3's own |
| the operation by its operands, the destination only converts (`tsr_destination`; type-system-rework #1235, task 4.8; the AB3 cases `ab3_scenarios`, `ab3_chain_orders`, `ab3_destination` of `tests/ab3/model/expr-tsr-ab3` and `ab3_fold_division`, `ab3_fold_shift_quick` of `tests/ab3/model/expr-tsr-ab3-fold`; the expr-tsr tests of `tests/blitz2` measured with AmiBlitz3's compiler, 2026-11-28) | the original's rule: the type of the destination (the type so far) computes the operation, a Quick under a whole destination is cut to its whole part before it is used: `r.l=q LSL 2` 4 for `q=1.5`, `adr.l=base+q*4` 2097156, `x.w=w+v+q*2` 9 for `w=3`, `v=4`, `r.l=l+q+p` 13 for `l=10`, `p=2.75`, `r.l=(l+q+p) AND 255` 12 and `r.l=NOT (l+q+q)` -13 for `p=1.5`, `r.l=q+f` 1 for `f=0.5`, `r.l=s/2*2` 6 for `s=7`; under a Quick destination a whole division keeps its fraction below a comparison: `x.q=(7/2=3)` 0; `x.l=1-q/3` 1 for `q=1.25` (its constant form `1-1.25/3` 0), `x.w=qb+(3 LSR 3)` 2 in both forms for `qb=1.75` | the rework's rule, the same in both modes (one core; spec `compiler/expression-types`, "Both compiler modes follow the rework's rules"): 6, 2097158, 10, 14, 13, -14, 2, 7; `x.q=(7/2=3)` -1 (the two constants folded as their variable form, task 3.4); a constant expression as its variable form: `x.l=1-1.25/3` 0 and `x.w=qb+(3 LSR 3)` 1 for `qb=1.75` | none: the rework (#1235) |
| every Quick operation in 48.16, the conversion of a 48.16 value to a Quick saturated (`tsr_quick48`; #1235; the AB3 cases `ab3_rules`, `ab3_quick48`) | 16.16 operations that wrap and a conversion that keeps the low 16 bits of the whole part: `z.q=q2*p2*r3` 6116 for 300, 300, 0.25; `y.q=q*40000` $9C400000; `Int(q+l)` -31070 and `Int(-q-l)` 31070, `Str$(q+l)` "-31070.5" for `q=1.5`, `l=100000` | 22500; $7FFFFFFF for each conversion (`u.q=-m` for `m=-32768` wraps to $80000000 in both, the 16.16 negation, the user's decision of 2026-11-30; a whole value wraps as in AmiBlitz3: `x.q=b+100000` $86A30000, `z.q=l` $86A00000); `Int` 100001 and -100001, `Str$` "100001.5" (without a destination the value as a Quick, a Long or a Float, decided at run time) | none: the rework (#1235) |
| comparisons and conditions on the full value (`tsr_compare`; #1235; the AB3 case `ab3_compare`) | a Quick sum beyond the Quick range wraps in 16.16 before it is compared: `If q+q>40000` false, `r.l=(q+q>40000)` 0, `While q+q>40000 ...` not entered for `q=20000.5`; also `If q*l` false for `q=16384`, `l=262144` (the expr-tsr-compare test) | the 48.16 value compared: true, -1, entered once | none: the rework (#1235) |
| `Mod` with a fraction (`tsr_mod`; #1235; the AB3 case `ab3_mod`) | `x.q=q MOD 2` 1 for `q=7.5` (also `5.25 MOD 2` 1, `-5.25 MOD 2` 0) | the floor Mod of the full value: 1.5 (1.25, 0.75) | none: the rework (#1235) |
| a whole `Mod` by a negative divisor (`tsr_mod_sign`; #1197, #1235; measured with blitz2-ab3 and AmiBlitz3's compiler, not in `tests/ab3`) | modlib's rule of the original: the remainder towards zero, the divisor added to every negative remainder: `7 MOD -3` 1, `-7 MOD -3` -4 | the same: the whole `Mod` calls modlib (`domodlong`, `domodword`), and AB3 mode links AmiBlitz3's modlib; BB2 mode's modlib has the floor Mod of #1197 (-2, -1), so the two modes differ here (as for `^`, #1189); the Quick and Float `Mod` are the port's own code in both modes | none: AB3 mode keeps AmiBlitz3's modlib, as for #1189 (the user's decision of 2026-11-28, type-system-rework 4.8); upstream is `AmiBlitz/AmiBlitz3` |
| a division by a run-time 0 (`tsr_div0`; #1235; the AB3 test `tests/ab3/model/expr-tsr-ab3-div0`, without runtime error checking) | as blitz2 1.95: a Long or Quick division by 0 gives $7FFFFFFF for every sign of the dividend (`rq.q=vq/zq` with `vq=-7.5`: $7FFFFFFF) | the originals' values (spec `compiler/expression-types`, "A division or Mod by a run-time 0"): a Long `/` the library's largest number, a Quick `/` (a 48.16 quotient) the largest Quick with the dividend's sign (`-7.5/0` $80000001); the division trap of a Byte or Word `/`, a Float `/` and a Word or Quick `Mod` as in the originals; with runtime error checking "Division by Zero" | the sign of a negative dividend's Quick quotient (the port's 48.16 division, as #200 in ldivlib) |
| Select/Case (`tsr_select`; #1238; the AB3 case `ab3_select`) | each Case converted to the Select's type before the comparison, as blitz2 1.95: `Select w` (`w=3`) matches `Case 3.5` and `Case f` (`f=3.5`), `w=4467` matches `Case l` (`l=70003`), `Select b` (`b=-1`) matches `Case 255` | each Case compared exactly in the wider of the two types (the fix of #1238, the same in both modes): no match, no match, `Case -1` | none: ours is the fix of an original bug |
| a constant with a point (`tsr_point_constant`; #1231; the AB3 case `byte_fraction_const` of `tests/ab3/model/plain`) | a constant with a point is a Float under a whole destination, converted towards zero: `rb.b=-1.5` -1 | a constant with a point is a Quick when its written value is exact in 16.16 (the fix of #1231, the same in both modes), rounded down at a whole destination: -2 | none: ours is the fix of an original bug |
| the reading of a decimal literal as a Quick or 48.16 constant (`quick_literal_exact`; #1250; the bug-orig test `compiler-quick-literal-exact` and the extension tests `literal-q48-const`, `literal-q48-const-whole` of `tests/blitz2`; no `tests/ab3` case, AmiBlitz3's code read at `@58a11658`: `consttype2` `'quick2`, the same code as the original) | the original's reading: the literal's FFP value cut down to 1/65536 (`x.q=30000.3` `$75304D00`, `q=32767.9999` the FFP value 32768.0, a Float that wraps); a constant with a point of 32768 and more beside a Quick is a Float operand, a whole constant beyond the Long range wraps | the port's reading, the same in both modes (one reader; the user's decision of 2026-12-03, "Beide Modi"): the written value cut down (`$75304CCC`, `$7FFFFFF9`), the largest Quick of its sign beyond the Quick range under a Quick destination; beside a Quick-class operand a 48.16 constant of the written value (`r.l=q*100000.5` 200001 for `q=2`, `r.l=q*5368709117` 1342177279 for `q=0.25`) | none: ours is the fix of an original bug (the exact reading) and an extension (the 48.16 constants) |
| a whole literal of 2^32 and more (`whole_literal_wrap`; #1248; the bug-orig tests `compiler-whole-literal-wrap*`; no `tests/ab3` case, AmiBlitz3's code read at `@f0414b11`: `.atoi`, the same unchecked adds as the original's `fetchdec`; not measured) | the original's reader: a literal whose add carries wraps silently (`r.l=4294967296` 0, `#c=4294967297` 1, `Data.l 4294967297` 1) | "Numeric Over Flow" at its line, the same in both modes (one reader; the user's decision of 2026-12-02, "Ja, beide Modi"), unless it is a 48.16 constant (#1250); 2147483648 to 4294967295 stay the Long of their bit pattern | none: ours is the fix of an original bug |
| a string Function left through `End Function` (`proc_endfunction_str`; #1240; the AB3 test `tests/ab3/model/proc-string-endfunction`) | as blitz2 2.10: no string is returned, the caller's string pointer ends one byte in front, `"abc"+fn{}+"d"` and `"abc"+fc{0}+"d"` give `"abd"` and a 0 | the empty string, `"abcd"` (the fix of #1240, the same in both modes) | none: ours is the fix of an original bug |
| refused operands (`tsr_refused`; #1235; measured with AmiBlitz3's compiler, not in `tests/ab3`) | "Illegal operator for this type" for a bit operator or shift under a Float destination (`rf.f=b AND 1`, `rf.f=b LSR 1`) and a shift of a fraction constant under a Byte (`rb.b=1.5 LSL 2`); "Bad data" for `Data.b -1.5,1.0` | compiled: a bit operator and a shift take whole operands, the destination converts (`b AND 1`, `b LSR 1` as for any destination; `rb.b=1.5 LSL 2` 6); `Data.b` with a point read as a Float and converted (the warning `datafrac` for a fraction) | none: the rework (#1235) |
| the expression matrix's cells of the rework (`tsr_matrix`; #1235, task 6.2; the AB3 tests `compiler-expr-1235-*` of `tests/ab3/model/exprmatrix/`, the cells the rework gives another value than the port before it, without the cells AmiBlitz3 refuses; and the whole products under a Quick of `dq-*-fix199-01`, `pq-*-fix199-01`, the cells of #199) | the original's rules: the values of 1.95, measured with v3.14.0 where they differ from them (`tests/corpus/tests-exprmatrix/measured.tsv`): a Quick sum or product beyond the Quick range wrapped, a Quick shifted as its whole part under a whole destination, `MOD` with the original's sign rule and without the fraction, a constant with a point cut towards zero; a whole product under a Quick type so far computed by quickmult, which has the CD's #199 (`vb * vl` in a Quick `$93DFFFFF`) | the rework's rules, the same in both modes (one core; spec `compiler/expression-types`): the values of the model's `EM_RULES_TSR` with AmiBlitz3's libraries (the port's values with the CD's), the deviations of AmiBlitz3's cells; a whole product is a Long, wrapped to the Quick (`$93E00000`, no library call) | none: the rework (#1235) |
| `wclash` (`tests/ab3/cli/wclash.ref.expect`) | two residents that define one constant with different values: no message, and the value of the resident loaded last is used (`clearhash`, `AmiBlitz3.ab3` 2622-2655 at `@58a11658`, puts each resident label at the front of its hash bucket and `findlabel2` takes the first match; the clash check of `reloadresident`, 6223, walks the empty `firstconst` as in BB2). `Residents = "wclash1.res,wclash2.res"` prints 2, the other order 1 (measured 2026-11-27) | the port's fix of #36, the same in both modes (one core): the warning `resclash` (rc 5), and the first resident's value as in BB2 (`findadd` walks `firstlabel` from its head): prints 1. A constant of the source replaces both, as in AmiBlitz3 | none: kept (the order is a side effect of AmiBlitz3's hash table, in no documentation of its own; the port names the clash) |

AmiBlitz3's test programs of G2 (task 5.1 of `ab3-mode-g2`, fetched
at `@58a11658`), in `ab3_cli` and `ab3_cli_ref`: `hex_error`
(`OPTIMIZE 1`), `hexdigits` (`_` names), `int_problem`, `int_tests` /
`int_tests_nostop` (`OPTIMIZE 4`, `SYNTAX 2`), `macro_test` (`@@`),
`kick13` (`OPTIMIZE 4`, `SYNTAX 2`; it ends after its first `NPrint`, so it
runs headless), `windowtags` (`@@` in a tag list; opens its window on the
Workbench screen and ends; compiled with `-r`: it has no `End`, case
`noend`), `memoryleak_test` (`OPTIMIZE 13`) and, since the change
`ab3-function-statement`, `jsr` (a `Function` called as a statement)
give AmiBlitz3's output; `unknown_function` (an include named without
extension, `.ab3` added) is "Procedure not found" in both; `exec_data`
is "Can't convert types" in both (since `ab3-pointer-assign`);
`int_tests` differs (table above).

AmiBlitz3's console output in CLI mode also names files it does not
need for compiling (`Blitz3:System/token_mapping_libs.txt`,
`token_mapping_userlibs.txt`, the debugger `Defaultdbug`); they are not
fetched.

AmiBlitz3 adds `Blitz3:Libs` to the multiple assign `LIBS:` when it
starts (`AmiBlitz3.ab3` 344-346 at `@58a11658`) and removes it when it
ends. `dos_AddAssign` (`Sourcecodes/Includes/dos.include.ab3` 1066-1075)
does not check the lock of the directory: without `Blitz3:Libs` it calls
`AssignAdd_` with lock 0, which succeeds, so `LIBS:` gets an entry
without a directory. The removal at the end then fails ("Could not
remove assign: Blitz3:Libs"), and every compile leaves one more such
entry. When the removal from `LIBS:` succeeds, AmiBlitz3 also removes
the assign `Blitz3:` itself (`AmiBlitz3.ab3` 1428-1440), also one it did
not make: a second AmiBlitz3 after it asks for the volume `Blitz3`. The
tests (`tests/ab3/cli.cmake`, `tokenise.cmake`) therefore have a `Libs/`
in each Blitz3 tree and assign `Blitz3:` before every compile. The
`Libs/` holds AmiBlitz3's `ab3pft.library` (its prefix tree, opened by
`prefixtree.include.ab3`; v3.14.0's `Libs/ab3pft.library`, fetched):
without it AmiBlitz3 stops with "Please install ab3pft.library V1.0 or
higher!" and writes nothing. `blitz2-ab3` makes no assigns and needs no
library.

## Measured share of AmiBlitz3's test programs (G3, 2026-11-04)

A throw-away run (not in the repository): every one of the 68 test
programs of `Sourcecodes/Amiblitz3/Tests` at `@58a11658` (67 `.ab3`, the
includes among them, and the tokenised `68k_crash_newtype`) compiled
once by `blitz2-ab3` (state of task 5.1 of `ab3-mode-g3`; the options of
each program's header: `-r` where it says `RuntimeDebug = 0`) and once
by AmiBlitz3 v3.14.0 in CLI mode, in Amiberry's A1200 (`default.uae`,
68020 + 68882), with AmiBlitz3's `Sourcecodes/Includes` and the whole
`BlitzLibs/Residents` of the same commit (`lesdebuglibtest` needs
`asmmacs.res`); compile only, the programs are not run. AmiBlitz3's
compiles ran under `reqtrap`, one `Assign Blitz3:` before each (it
removes the assign when it ends).

* **blitz2-ab3 compiles 48 of 68 (71 %)**; AmiBlitz3 itself compiles 57
  (84 %). Both give the same result (compiled or not) for 57: 47
  compile in both, 10 fail in both. G3 changes none of the 68: only
  three of them contain an escape or `@"…"` (`serial_read`,
  `fpu_test2`, `printlib_test`), and each stops at another difference
  first (below).
* Compiled by blitz2-ab3 only: `68k_crash_newtype`, a tokenised source
  with a companion `.xtra` of BB2's layout. blitz2-ab3 compiles it in
  BB2 mode (rc 0; the `.xtra`'s Macro Buffer of 40000 is freed with that
  size at its end, `ab3_cli` case `macrobuf_xtra`). AmiBlitz3 stops with
  "Garbage at the end of line" in line 1: in CLI mode it takes a file
  without the extension `.bb` or `.bb2` for text (`CLIModeSupport.ab3`
  449-466 at `@58a11658`).
* Not compiled by blitz2-ab3, by AmiBlitz3 (10): `benchmark2`,
  `putdiskobject`, `quickdivtest`, `serial_read`, `statementcalls`
  ("Can't Convert Types" in `error.include.ab3` 226: its optional
  parameters `@errorcode.l`, `@onlyonce.l`, `@titletext.s`, G4),
  `function_problem` (`Test{2}` of `Function.b Test{vaue.b, @text.s}`,
  "Not Enough Parameters", G4), `benchmark` (`FAST` in
  `convert.include.ab3` 219, G4), `data_constants` (`Data.w #c`, G5),
  `double_print`, `fpu_test2` (`OPTIMIZE 3`/`6` have bit 2, "Not
  supported: OPTIMIZE 2 (FPU)", G6).
* Not compiled by either (10): `ab3_Errors`, `dimcrash`,
  `errorInIncludes` (errors on purpose; the texts differ, e.g.
  `dimcrash` "Syntax Error" against AmiBlitz3's "Can't convert
  types"), `include_dc`, `include_dc_main` ("Illegal Immediate Value" in
  both: a `testme` label as an immediate), `includes_test` (`.h`
  includes), `_new_includes` (includes not in the repository),
  `printlib_test`
  (both stop at line 80, `MOVE.l #test2start-#test2end`, "Constant
  not found"; its `Dc.b "J~"` compiles, a `~` in a string being an
  ordinary character, #966),
  `unknown_function` (on purpose), `exec_data` (AmiBlitz3's type rule
  of the assignment, since `ab3-pointer-assign`; `ab3_cli`,
  `ab3_cli_ref`).
* `int_tests` and `joystick_test` (headers `RuntimeDebug = 1`) compile
  with runtime error checking (their `Stop` hangs at run time,
  "Differences" above; with `-r` it is "Debugger must be enabled for
  STOP"). `windowtags`, `setwindowpointer`, `hunktest` compile. The
  research table (G2 research §9) expected 54 after G2 and G3; its
  figures are upper bounds.
* **After G4 (2026-11-05, change `ab3-mode-g4`): blitz2-ab3 compiles 50
  of 68 (74 %)**, the same result as AmiBlitz3 for 59 (49 compile in
  both, 10 fail in both). Measured the same way with blitz2-ab3 before
  and after the change, with only `all.res` in `Residents` (without
  `asmmacs.res`, `lesdebuglibtest` stops in both: 47 and 49 there).
  New: `function_problem` (`5`, `ab3_cli` case) and `serial_read`
  (compile only). The others that stopped at G4 features now stop
  later: `benchmark2`, `quickdivtest` (`Function.d`,
  `eclock.include.ab3` 405, G6), `putdiskobject`, `statementcalls`
  (`.d` in `useful.include.ab3` 623, G6), `benchmark` (68020 assembler,
  `convert.include.ab3` 609, G7).

### AmiBlitz3's includes with `\\` or `@"`

79 files of `Sourcecodes/Includes` (the includes, `NTUI/`, `PE/`) contain
`\\` or `@"`. Each was compiled as the include of a main source with
AmiBlitz3's header (`Residents = "all.res"`), `OPTIMIZE 4` and
`XINCLUDE "…"` / `End`, by both compilers, compile only.

* **blitz2-ab3 compiles 4**: `clipboard2.include` (`"\\n"`),
  `datetime.include` (`"\\0a"` at its top level), `longlong.include`
  (`@"0"`) and `PE/printer.include` (`"\\n"`).
  AmiBlitz3 compiles these four too (and 35 more, 39 in all); 35 fail in
  both. Five more do not end under AmiBlitz3 (the compile hangs or
  ends the emulator session: `camd.include`,
  `PE/ISO9796_hbci4java.include`, `PE/ISO9796p1.include`,
  `PE/ISO9796Part1.include`, `PE/ISO9796Part1_byte.include`); blitz2-ab3
  gives a compile error for them like for the other failures.
* Of the 35 that AmiBlitz3 compiles and blitz2-ab3 does not: 31 stop at
  `error.include.ab3` 226 (the optional parameters, G4: the file is
  included by them, the include's own text behind it is not reached;
  `error.include.ab3` compiles since G4, case `inc_error`, the 79 files
  were not measured again),
  3 at `useful.include.ab3` 623 (`Function.s double2str{f.d}`, the type
  `.d`, G6; the escapes and `@"…"` in the lines before it are accepted,
  e.g. `Case @"{"` at line 384) and `ntui.include` at its `OPTIMIZE 2`
  (G6).
* Failing in both (35): the other errors come from the wrapper or from
  libraries: the `NTUI/obj.*.ab3` files need the constants of
  `ntui.include.ab3` ("Constant not found"), `keyread.include` and
  `NTUI/png.ab3` call `dos_Exist{}` and `error{}` of includes the
  wrapper does not include ("Procedure not found"), and 10 call the
  jpeg.library (AmiBlitz3: "Library not found: $0026"; blitz2-ab3 stops
  earlier, at `error.include.ab3` 226). The jpeg declarations are in
  `OsLibs`, but as library 194: since AmiBlitz3 commit dbc34db6 the
  command entries of 14 OS libraries still name their old numbers (38
  for jpeg), a fault of v3.14.0 reported upstream as
  AmiBlitz/AmiBlitz3#131.
* `ab3_cli`/`ab3_cli_ref` case `inc_datetime`: `datetime.include.ab3`
  (fetched, `cmake/fetch-originals.cmake`) in `Blitz3:Sourcecodes/
  Includes`, its month names joined with `\\0a`, its date functions under
  `inject datestamp=`; both compilers give the same output.
* Case `inc_longlong`: `longlong.include.ab3` (fetched), `!ll_ToStr` (a
  `While` loop around nested macros ending with one-line `If`s, section
  "Macros" above) and `@"…"` chunk IDs written to a file and read back;
  both compilers give the same output. The other two need a clipboard
  or printer device (compile only).

## Spike result (2026-10-31)

Phase 0, no compiler change: today's blitz2 (build of `main`) with
AmiBlitz3 v3.14.0's BigLibs, A1200 in Amiberry, through the corpus
runner (`corpusrun`, tedstub, reqtrap; a throw-away pass file, nothing
of AB3 in the repository).

**Libraries.** `baseLibs`, `utilLibs`, `OsLibs`, `csLibs` (58 + 98 + 71
+ 30 = 257 libraries) **do end with the end mark** (a long 0), and AB3's
`load_biglibsfile` stops at it too; the plan's "no end mark" was wrong.
Joined in AB3's load order as `acidlibs` = base + util and `deflibs` =
OS + cs, the end mark of the first file of each pair dropped. blitz2
loads them unchanged. `blitzlib numbers`: no library number twice.
`blitzlib check` (each library taken out): no errors, 51 warnings in 15
libraries, all "code refers into the error check area, dangling without
debugger" (the class the CD's originals had). Token list
(`bbsrc tokens`): 4645 = 210 compiler + 4435 library tokens; 10 names
twice (`STOP` as 68000 mnemonic and library `$ED12`; `fadd`, `fsub`,
`fmul`, `fdiv`, `fneg`, `MakeDir`, `DBactive`, `PeekMax$` in two
libraries each) – AB3's own state, not a break. Every internal entry
blitz2 calls (the 81 tokens `$C000`–`$D404` of `main.h`, and
`$BF00`) is in the AB3 library of the same number at the same token;
AB3 only appended entries
(memlib to `$C00C`, runerrlib to `$C320`, arrayslib to `$C406`,
staticslib to `$C509`, strings1lib to `$C603`, strings2lib to `$C704`,
exitslib `$C801`, lmullib/ldivlib `$CA02`/`$CB02`, wbstartuplib
`$BF01`). AB3's `makeLibInits` passes the same values to the same
libraries as BB2's.

**Programs.** From `Sourcecodes/Amiblitz3/Tests` (embedded header cut
off, tokenised with `tedsrc tok --blitz2 … --lib` on the joined BigLibs):
`atoi`, `compilersignals` (`WBStartup`, `FromCLI`, `NumPars`,
`ProgDir$`, `Par$`, `Delay_`), `data_restore_in_function`, `exec_data`
and `localization` (both with AB3's `all.res` as resident, through a
`.xtra` with a full path), `fabrizio_speedquestion`, `memoryleak_test`
(its `OPTIMIZE 13` line removed; dynamic `Dim List xyz.s(0)`, 8000
items, `ClearList`, `AvailMem_`), `setint` (`SetInt 5`),
`test_newtypes`, `trim` (`Trim$`): **all compile and run with plausible
output** (the same twice, executables identical). Own probes with the
same libraries: files (`OpenFile`, `FileOutput`, `ReadFile`, `Edit$`,
`Eof`, `Exists`), banks, `AllocMem_`; lists of newtypes (`AddLast`,
`KillItem`, `FirstItem`, `LastItem`, `PrevItem`), arrays of newtypes;
procedures with strings, `Select` on strings, string compares, `Data$`,
string growth to 2000 characters; FFP `Sin`/`Cos`/`Sqr`, long
multiply/divide: output equal to the same source compiled with BB2's
libraries where both have the commands. Runtime error checking on: the
same programs work. Not compared with AB3's own compiler (that is the
reference test of G1).

**Failures and causes:**

| Program | Result | Cause | For |
|---|---|---|---|
| probe `a.f^10` | "Library not Found" | blitz2 calls the float power as token `mathq` × 128 + 1, `mathq` = library 192 (`main.h`, `eval.c` `dopow`); in AB3 the math library is number 44 (token `$1601`, `AmiBlitz3.ab3` 14565) and 192 is an OsLibs library | G1: the only hard-coded user library number in blitz2; per mode |
| `data_constants` | "Garbage at End of Line" at `Data.w #test1,#test2,3,-1` | constants in `Data` | G5 (known) |
| `hexdigits` | "Syntax Error" at `NPrint Bin$(_start)` | a variable name beginning with `_` is not accepted in an expression (the assignment `_start.l = …` compiles) | language, new: G2 or G5 |
| `elmoreinclib` | hangs | the unregistered ElmoreInclude library shows its alert "CLICK MOUSE TO CONTINUE" at start (the library's own behaviour, also under AB3) | none; not usable headless |
| `exec_data`, `localization` without resident | "Type Not Found" | `ExecBase`, `Locale` come from `all.res`; with it they work | G1: header residents relative to `BlitzLibs/Residents` |

The other programs of the test directory were not tried: they need
`OPTIMIZE`/`SYNTAX`, optional parameters, `@@`, FPU or 68020 code, wait
for the mouse or for input, or open windows. Tokenising pitfalls of own
sources (not AB3's): AB3's and BB2's command and mnemonic names become
tokens inside identifiers (`show{`, `add{`, `sub1` failed as names).

**What G1 must therefore contain** (beyond section 1): loading the four
BigLibs in AB3's order (the existing loop, no end-mark change); a
per-mode value for `mathq` (44 in AB3 mode); AB3's compiler token table
and AB3's library tokens for the tokeniser; residents from the header,
resolved relative to the residents directory (the `.res` loader as is).
Not needed for BB2-language AB3 programs: any new internal entry
(`$C405`/`$C406`, `$C502`–`$C509`, `$C602`/`$C603`, `$C703`,
`$C31F`/`$C320`, `$CA02`/`$CB02`, `$C801`), a change of the init
conventions, the plugin mechanism. Add to G2/G5: identifiers beginning
with `_`. Still unknown: the debugger with AB3's debuglib (out of
scope), `.d` fields in residents (no AB3 program of the spike used one),
and whether outputs equal AB3's own compiler (G1's reference test).
