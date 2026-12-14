# Design

## Context

- lmullib (`libs/acidlibs/lmullib.c`, system library 64835, $CA00 quickmult, $CA01 longmult) is linked whole into every program with a Long or Quick `*`; a routine added there would change every such executable. A new library is linked only into programs that call its functions.
- The original routines: `archive/aminet/amibl2src/bblibsrc/lmullib` (the SWAP addition of the partial products); the library capture `libtest_lmullib` holds their results as `[orig]` blocks (`libs/tests/expected/libtest_lmullib.txt`, recorded from the CD's library, 11 blocks of up to 4096 pairs plus edge values).
- A library function with two arguments gets them in d0 and d1 and returns in d0 (Blitz library convention), the registers the operator's routines take; the user-level register rule (`libs/register-contract`) asks a function to keep a3-a7 only.
- The Blitz functions `OldMul{}`/`OldQMul{}` (`~/.local/share/bb2-c-work/analyse-199/oldmul.bas`) were checked in the emulator against the original library with 3000 pairs (`docs/libs/bb2-readme.md`).
- Library numbers free in every `libs/variants/*/libnums.h`, the CD's `LIBNUMS.BB` and `BUM9B`/`BUM10A` `LIBNUMS.BB2` and AmiBlitz3's `libnums.ab3` (two copies): 5, 38, 63, 77, 95, 97, 115, 165, 166 (grep of the lists, 2026-11-22; the library files under `archive/` and AmiBlitz3's binary libraries: task 1.1).

## Goals / Non-Goals

**Goals:** the original's products, bit for bit, at the cost of the original operator; no change of any existing result.

**Non-Goals:** see the proposal, "Not in scope".

## Decisions

The user's decisions 1-2 are in the proposal.

1. **A command library "bb2mullib" (working name) with two functions**, `LMulBB2` (Long, `.l` arguments and result) and `QMulBB2` (Quick), each an assembler entry (`BLITZ_ASM_ROUTINE`, as longmult/quickmult) with the original's instructions; no init, no finit, no error checks (an overflow is the point, not an error).
2. **The original code, not the port's longmult with a correction.** The routines are the translation of the archive's lmullib, so the results are the original's by construction; the 3000 pairs and the capture prove it.

### Planning choices (mine)

- `Point: "as fast as the operator" read as the original's operator (the CD's lmullib, the routine the functions copy), not the port's faster longmult — the user may mean the port's operator — L2 Possible / I2 Medium / E2 Reasoned → Plan`. The budget's target is the original's `a*b` (`perf-original`); faster paths with the same results are allowed but not required. Speed alone is not I3 (catalog).
- `Point: inside a larger expression the compiler saves its live registers around a library function (savem), around the operator not: a few cycles more than the operator there — L3 Likely / I1 Low / E2 Reasoned → Monitor` (named in the docs; the simple assignment `seed=LMulBB2(seed,69069)+1` has none).
- `Point: the library test compares with lmullib's [orig] blocks (same vectors, the new tokens) rather than recording the new library against the CD — the CD has no such library — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`. The new capture's expected data is the port's output (`libs-update`), and a check of the test asserts that each block's checksum equals the `[orig]` checksum of the same block of `libtest_lmullib`.
- `Point: Quick arguments of Long values — QMulBB2(300,300) converts the Long constants to Quick as any Quick parameter does — L1 Unlikely / I1 Low / E2 Reasoned → Monitor`.

### Order

Not in the eval.c line (no compiler file). No shared file with `console-break-option` (it adds no `acidlibs` library any more).

## Risks / Trade-offs

- [A source that uses `LMulBB2` as a variable or label] → tokenised as the function after the library is added. No hit in AmiBlitz3's sources and the port's libraries for the names.
- [Not available with the CD's libraries or in AB3 mode] → "Token Not Found"; the OldMul{} text stays for them (the proposal's planning choice).

## Findings of the implementation

- **Library number 115** (task 1.1). 166 and 165 are taken: AmiBlitz
  2.42's `libnums_by_num.bb2` (`archive/aminet/ab2.42-distri`) lists
  nStringlib 166 and nMemorylib 165, and their library files are in its
  `Deflibs` and in AmiBlitz3's `BlitzLibs/utilLibs` (`blitzlib decls` over
  every file under `archive/` and of the AmiBlitz3 checkouts and backup).
  Of the design's list, 5, 38 and 63 are libraries in AmiBlitz 2.42/2.45
  and AmiBlitz3 files (camd, jpeg, sndfile wrappers), 77 and 97 are named
  in AmiBlitz3's `sorted_libnums.ab3` (copperchunkylib, ctrlclib); 95 and
  115 are free everywhere. 115 taken (also named free by basic-testlib,
  D11); `blitzlib numbers` accepts it in the build of every variant.
- **The generator's second number.** The routines are the original's
  (`asmcmp_bb2mullib`: 26 and 31 instructions identical with the CD's
  lmullib; `libtest_bb2mullib_orig`: the 11 blocks equal the `[orig]`
  blocks of `libtest_lmullib`). From 4711, `seed=LMulBB2(seed,69069)+1`
  gives 325384060, then -1612219560 (unsigned 2682747736); the operator
  gives -1612219827. The proposal's and the spec scenario's 535264088 and
  535263821 are these values with bit 31 cleared (AND $7FFFFFFF): the
  scenario "A generator" needs its second value corrected (not changed
  here; reported).
- **The library capture's qualifier.** A library without an original has
  its cases as `KEY [fixed #N]` (libscmp: the orig set judges only a
  program whose cases are all `[fixed #N]`; `libs-update` with
  `LIBS_UPDATE_NEW`); libscmp has no qualifier for an extension, so
  `libtest_bb2mullib` uses `[fixed #1036]` like compilerlib's
  `[fixed #1178]`.
- **The routine names of the capture.** `libtest` gets the names of the
  routines as an argument (`$CA00,$CA01`): the block checksums include
  the key, so only with lmullib's names can they equal its `[orig]`
  blocks. The KEEPS case is libtest's "lost registers" case (d2-d7, a0-a3
  and a6 marked, all kept), as for compilerlib.
- **The benchmark.** The loops are in a program of their own,
  `tests/perf/bench/bmulbb2.bas` (`bmulbb2.lmulbb2`, `bmulbb2.qmulbb2`),
  not in bmath: perf-original compiles every program of `perf.pass` with
  the CD's libraries, which have no bb2mullib, and `bmath` is tokenised
  with the original's token list. The header `; @port-only` tokenises a
  program with this build's token list and leaves it out of `perf.pass`.
  Two runs: 383.2/383.3 against the original's `c=a*b` 383.0, 434.7/434.8
  against its `q3=q1*q2` 434.0 (bmath's targets); 0.3 and 0.8 cycles
  above them, measured in another program.
- **"Token Not Found".** On main the test's source does not tokenise the
  names (the port's list has no such tokens): "Array not yet Dim'd". With
  the CD's libraries and blitz2 1.95: "Token Not Found : $3982." (the
  declared deviation).
- **Checks on main 042634eb8 + the two commits.** `ctest --preset host`
  260 of 260; `ctest --preset all -R 'blitz2_|libs_tests|libs_emulator|corpus$'`
  1012 of 1012; `ctest --preset perf` 28 of 28; `ctest --preset site` 24
  of 24; the prev comparison (`ctest --preset all -R prev`, prev = main)
  with `PREV_INTENDED="blitz2/acidlibs;blitz2_original_products_prev:original-products"`;
  the work disk keeps 188 of 1756 blocks free (`release-packages`,
  `release_packages*`, `release_readme*`).
