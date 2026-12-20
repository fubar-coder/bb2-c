# Tasks

## 1. The build's flag

- [x] 1.0 Prerequisite, a fix of its own outside this change: the compiler saves and restores a4 around a library command with a parameter in a4 (`Window` with BitMap#). Done 2026-12-20: #1443, test `compiler-lib-param-a4`.
- [x] 1.1 A variable beside `debugga` (`compile.c`), set from the option at the start of the compile, unchanged by `dorunerrson`/`dorunerrsoff`, also valid in direct mode. Verify: build without warnings, no result changes (`prev_results` and the prev compile tests). Done 2026-12-20: `callframes`.
- [x] 1.2 Run Gosub and Return on different sides of RunErrsOff/RunErrsOn with the unchanged compiler and record what happens (the issue names it from reading only). Verify: the test of 5.4 fails before group 2. Done 2026-12-20: design.md, "Evidence"; the test is `tests/runerrs-calls.test.bas` in this directory until group 2.

## 2. Procedures and Gosub

- [ ] 2.1 `dofunc2`: `locvaroff` starts at -4 in a checked build; the limit of the locals and `getstlen`/string parameters checked. Verify: `t05_proc` and the procedure tests of `tests/blitz2` pass.
- [ ] 2.2 `dogosub` and the template of `doongo` (with its displacements) as in design 3. Verify: tests of 5.1.
- [ ] 2.3 The small embedded library (design 3) with the routines for Return and Pop Gosub, each with an entry without the check; `doreturn` and `popreturn` call them, the entry by `debugga`. Verify: tests of 5.1 with the port's and the CD's libraries; a program without Return and Pop Gosub does not link it; Return has 6 bytes.

## 3. The main program

- [ ] 3.1 `makeinits`: the root frame behind varslib's init; `endop`: A4 set, `unlk a4` before the final `rts`. Verify: `End` from a nested procedure, running off the end, return code 0.
- [ ] 3.2 `ctrlcend` in `runerrlib.c`: `ostack + 12`. Verify: the Ctrl-C tests (return code 20); only `acidlibs` and the runerrlib objects differ in `prev_results`.
- [ ] 3.3 Start from the Workbench, from the CLI with arguments and by TED: arguments and `WBStartup` as before. Verify: the existing tests of cliargslib and wbstartuplib with runtime error checking.
- [ ] 3.4 Check the inits of the RWE userlibs for a use of the stack pointer. Verify: the result is written into design.md.

## 4. SetInt and SetErr

- [ ] 4.1 `setint2` and End SetInt: the frame between the `movem` and `gosup`. Verify: test of 5.3; the tests of #1069 and #1073 pass.
- [ ] 4.2 `doseterr`: the two longs, the restore at the start of the handler. Verify: test of 5.3.

## 5. Tests (BASIC test model in `tests/blitz2`, `extension = 1439` where the original differs)

- [ ] 5.1 Frames and list: the walk to the top from three nested procedures, recursion through Gosub, shared labels, On..Gosub with and without a match, Pop Gosub, Return without Gosub in the main program and in a procedure, `$6753` on the stack, Return in an open For. Verify: pass with the port's and the CD's libraries; each check test fails with the check removed.
- [ ] 5.2 Leaving procedures: Statement and Function Return inside a subroutine, with and without parameters, string parameters and string results; `UNLK a4` with an own `RTS`; assembler that saves A4. Verify: pass.
- [ ] 5.3 SetInt with Gosub and a Statement while the main program runs nested Gosubs; SetErr in a subroutine with an error in a nested procedure. Verify: pass, also as an executable without TED.
- [ ] 5.4 RunErrsOff/RunErrsOn: both directions for Gosub, Return, Pop Gosub and a procedure. Verify: pass; fails before group 2 (1.2). The test exists (1.2): move it to `tests/blitz2` and add the cells of the original, with `extension = 1439`.
- [ ] 5.5 TED: a program with nested Gosubs and procedures under the debugger: step, OVR over Gosub and a procedure, EVL of a local, EXC with a Gosub. Verify: the `debugger_*` sessions and one new session with its twin.

## 6. Results and measurements

- [ ] 6.1 The prev comparison: executables without runtime error checking identical; the checked ones, `acidlibs` and the runerrlib objects named with `PREV_INTENDED`, the list kept in this change's directory. Verify: `prev_results` and the prev compile tests pass.
- [ ] 6.2 On the A500: cycles, code size and stack of Gosub/Return, of a procedure with and without locals, before and after. Verify: the table is in design.md and the commit message.
- [ ] 6.3 `memory_a500`: within its margin, or the values lowered and named. Verify: passes.

## 7. Docs and site

- [ ] 7.1 `docs/blitz2`: a page on the frames (layout, list, root, SetInt, SetErr, the rule for A4, also for libraries), the entries in `deviations.md` and `extensions.md`. Verify: review; current state only.
- [ ] 7.2 Site: the rule on `language/inline-assembler.md`, the entry under "Extensions". Verify: `ctest --preset site`.
- [ ] 7.3 A comment on #1438 (what is done here) and #1430 (the layout to read). Verify: texts shown to the user first.

## 8. Acceptance

- [ ] 8.1 Clean rebuild without warnings; `ctest` presets `all`, `bug-orig`, `originals`, `site`. Verify: no failure beyond the known ones, each named.
- [ ] 8.2 `openspec validate compiler-call-frames --strict`; the specs applied at the archive.
