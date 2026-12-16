# Tasks

Every group: results byte-identical to the previous commit, a build without
warnings, `ctest --preset host` passes, the named emulator tests pass.

## 1. Tests before the move

- [x] 1.1 TED scripts for Compiler Options and runtime options: open, change switches, buffer sizes, a library maximum and a resident name, OK and CANCEL, save the `.xtra`; verify dumps and `.xtra` files are the same in the current and the `prev` build
- [x] 1.2 TED scripts for NEWTYPES (list, fields, name typed, unknown name), calculator (three number bases, an error) and CLI argument (OK, CANCEL); verify as in 1.1
- [x] 1.3 TED scripts for CREATE RESIDENT, LOAD DEBUG MODULE, STOP during a compile, PANIC during a run, RUN after a run, RUN after a failed compile, `CloseEd` and `NoCli`; verify as in 1.1
- [x] 1.4 A test that loads and saves an `.xtra` whose switch words have bits other than bit 7 set; verify the bytes against the `prev` build

## 2. Options as data

- [x] 2.1 `struct b2options` with today's defaults (D1); code generator, `.xtra` load and save read and write it, the requesters copy to and from their gadgets; verify the scripts of 1.1 and 1.4 and the corpus
- [x] 2.2 `b2_setoptions` and the calls for the library maximums (D2) replace `optsnap` and `optsdone`; verify the scripts of 1.1
- [x] 2.3 Describe the structure in `docs/architecture.md` 3.4; verify the named functions exist

## 3. Simple dialogs to TED

- [x] 3.1 Compiler Options, runtime options and CLI argument to `programs/ted/src/compui/` (D8), the arrow images before `b2_create` (D7); verify the scripts of 1.1 and 1.2
- [x] 3.2 Move the port's check of #8 to a TED script with `inject`; verify it passes, and fails with the check of the allocation taken out
- [x] 3.3 Version requester to TED, the version as data from the compiler; verify `ted-outmem-blitz2-init-verreq` and the start scripts

## 4. File names from TED

- [x] 4.1 `b2_writeexe` and `b2_writeresident` take the name, TED asks for it; the headless editor passes the answers of its jobs; verify the scripts of 1.3 and the corpus

## 5. Calculator and NEWTYPES

- [x] 5.1 `b2_eval` and the calculator in TED; verify the script of 1.2, including an expression with an error and a compile after it
- [x] 5.2 Read access to the types and the NEWTYPES requester in TED; verify the script of 1.2

## 6. Messages, phases and progress

- [x] 6.1 The message event replaces `ed_error`, `msg_errpos` and `msg_warning` (D4) in TED, the headless editor and `blitz2-compiler`; verify the warning tests, the command-line tests and the bug-orig tests of the compiler
- [x] 6.2 The phase event replaces the pointer calls, the width for the progress bar comes with the compile call; verify the progress tests

## 7. STOP and the buffers question

- [x] 7.1 "Not Enough Object Memory" as a request to the host (D6); verify `compiler-newallox-fallback` and a script for the answer "make smallest"
- [x] 7.2 STOP window and exception to TED and the headless editor, the stop variable given with the compile calls (D5); until group 8 the run uses them through the host; verify the scripts of 1.3 and the `run=` jobs with PANIC

## 8. Running the program and direct mode

- [x] 8.1 A test for PANIC while a direct mode line is compiled or runs, then a compile and a second run; verify it passes before the move
- [x] 8.2 `b2_directbegin`, `b2_direct`, `b2_directend` in the compiler, called by the trap stub, `B2_BUSY` for the refused calls (D11); verify the debugger tests, the tests of #1268, 8.1 and a test for both scenarios of "The state of a running program is protected"
- [x] 8.3 `b2_program` and `shared/progrun/` with process, trap stub and PANIC (D10), linked by TED and `tedstub-c`, not by `blitz2-compiler`; verify the scripts of 1.3, the `run=` jobs, `compiler-createproc-fail`, the tests of #1069 and the debugger tests
- [x] 8.4 The debug module to the host (D12); verify `compiler-loaddmod-pointer`, the debugger tests and the memory test
- [x] 8.5 Describe run and direct mode in `docs/architecture.md` 3.7 and 3.8, move the places named in `docs/blitz2/deviations.md`; verify the named functions exist

## 9. The COMPILER menu

- [x] 9.1 Menu texts and dispatch to TED, `b2_menu` replaced by the calls of D3, the headless editor maps its item numbers; verify all TED scripts and the `menu=` jobs

## 10. The boundary

- [x] 10.1 Remove the unused services and Intuition types from `b2host.h`; add the build check (D9) and its test with a broken object; verify both
- [x] 10.2 Update `docs/architecture.md` (1.2, 3), `docs/structure.md`, `docs/blitz2/deviations.md` and `tests/README.md`; verify no removed name is left in `docs/` outside the description of the original
- [x] 10.3 Run `all`, `bug-orig` and `originals` on a clean rebuild; report the sizes and a4 areas of `ted` and `blitz2-compiler` before and after, and the memory test's figures
