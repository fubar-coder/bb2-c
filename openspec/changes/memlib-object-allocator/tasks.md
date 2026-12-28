# Tasks

This change covers memlib and its existing callers. String ownership, the
arena, compiler changes and #1455 belong to `string-memory-management`.
For each result-changing commit, name the affected outputs in the commit
and in `PREV_INTENDED`. Keep long lists and measurement reports here.

## 1. Establish the baseline

- [ ] 1.1 Extend the memlib cases in `libs/tests/systest.c` for local and global frees with incorrect lengths, calls through membase and nested list lifetimes. Run `libs_emulator` and `libs_emulator_originals` before changing memlib and confirm the existing KEEPS and condition code checks still pass.
- [ ] 1.2 Record the current memlib and linked program sizes, Exec allocation and free counts, peak and retained bytes, largest free block and 68000 cycles. Include explicit frees, procedure exit, `bproc.pstr`, `bproc.fstr`, `bproc.pgrow` and `brec.rec20`. Save the workloads and results for repeatable comparisons on Chip-only and Fast RAM configurations.
- [ ] 1.3 Audit tests that inject allocation failures or match Exec sizes. List affected cases and their intended failure points here. Verify the baseline with the existing memlib exhaustion, SetErr and cleanup regressions.

## 2. Add the sized interface and individual blocks

- [ ] 2.1 Define the internal allocation and sized release entries in `libs/acidlibs/memlib.c` and the internal library declarations. Document arguments, results and preserved registers in `docs/libs/bb2-readme.md`. Check the token table and membase offsets against the baseline and exercise the new entries in port-only register tests.
- [ ] 2.2 Implement checked size arithmetic and tracking for individual blocks. Test a 97-byte request and a 24-byte request with MEMF_REVERSE and MEMF_CLEAR. Verify exact Exec flags, four-byte alignment and release by address and original size alone.
- [ ] 2.3 Handle failed individual allocations and size overflow. Force both paths and verify NULL without a Blitz trap, no truncated Exec request and no change to previously allocated objects. Exercise free-all followed by finalization and check that each outstanding block is freed once.

## 3. Implement pool allocation and release

- [ ] 3.1 Add 384-byte slot areas with a header sized in multiples of eight. Test the boundaries of the 12, 16, 24, 32, 48, 64 and 96-byte classes. Verify 32 mixed requests of 1, 8, 9 and 12 bytes share one pool, all addresses are longword aligned and strides divisible by eight preserve eight-byte base alignment.
- [ ] 3.2 Implement public pool creation and flag routing. Trace AllocMem and TypeOfMem to verify one attribute query per new pool, explicit CHIP and FAST restrictions, unrestricted placement and unchanged flags for unsupported combinations and requests above 96 bytes. Force pool creation failure and verify the same failure contract as in 2.3.
- [ ] 3.3 Link free slots and maintain the available pools for each class. Fill a pool, free a dirty slot and reuse it with MEMF_CLEAR. Check every requested byte is zero and neighboring live objects retain their addresses and contents.
- [ ] 3.4 Implement cached address lookup and the class search including full pools. Interleave pooled and individual blocks of equal size, free them in mixed order and verify cache hits, misses, direct block fallback and reuse of a formerly full pool.
- [ ] 3.5 Implement the shared reserve and invalidate cached references before removal or reuse. Empty three Fast RAM pools across classes and verify only two remain. Reuse a 12-byte class pool for 96-byte slots without another Exec allocation. Check the last free in a Chip RAM pool immediately returns it to Exec even for MEMF_ANY.
- [ ] 3.6 Prefer compatible Fast RAM when both types have space. Verify a partially occupied CHIP pool supplies an unrestricted request before Exec is asked for more Fast RAM, and an explicit FAST request never consumes CHIP storage. Document selection and reserve rules in `docs/libs/cmdlibs-port.md`.
- [ ] 3.7 Extend free-all and finalization to active and reserved pools. Test both cleanup paths with live pooled objects, spares and individual blocks. Verify no leaks, double frees or stale references after repeated cleanup and reinitialization.

## 4. Route legacy lists through the allocator

- [ ] 4.1 Route localloc and globalloc through the shared allocator with the eight-byte block header. Test payloads of 88 and 89 bytes, alignment after pool reuse and exact flag forwarding through banklib. Verify a legacy block can occupy the last compatible slot alongside a caller-owned object.
- [ ] 4.2 Release blocks by stored size in locfree, globfree and the single pass through freelast. Verify the mismatched-length cases and a nested call with local, global and caller-owned objects. Only local blocks expire on return. Check the existing header bucket and register tests.
- [ ] 4.3 Preserve the unconditional legacy out-of-memory path and #1071's usable global header. Inject failures for pooled and direct requests through both legacy entries with runtime checks on and off. Verify SetErr catches the error, ExecBase survives and subsequent allocation succeeds. Update affected injection cases from 1.3 and confirm each still reaches its intended failure.
- [ ] 4.4 Exercise program end, runtime error, SetErr, debugger exit and explicit free-all with nested lists and shared pools. Check allocation tracking for leaks and duplicate releases, including finalization after free-all. Update the memlib lifetime and cleanup notes in `docs/libs/cmdlibs-port.md` and record intended deviations in `docs/libs/deviations.md`.

## 5. Measure and verify integration

- [ ] 5.1 Repeat the baseline workloads and measure sequential, reverse, mixed and repeated same-pool frees separately from scope exit. Report cycles, linked sizes, actual header sizes, Exec traffic, peak and retained bytes and largest free block. Include sparse pools, repeated last-slot releases and the 96/97-byte boundary. Explain regressions and verify the perf budgets against repeated runs.
- [ ] 5.2 Perform a clean warning-free Amiga build with `BLITZ2_PREV=ON`. Run the host, all, bug-orig, originals and perf CTest presets. Verify expected original-bug outcomes, legacy and third-party compatibility and the A500 memory results. Reconcile all byte differences against the named memlib, acidlibs and linked program outputs.
- [ ] 5.3 Check every scenario in `specs/libs/object-memory/spec.md` against the test results and confirm `libs/local-memory` still holds. Run `openspec validate memlib-object-allocator --strict` and verify it passes.
