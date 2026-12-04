# Bugs in tools we use

Bugs found in third-party tools while working on this repository, with
a reproduction and their effect here. A report that is filed upstream
names its URL at the top.

| File | Tool | Effect here |
|---|---|---|
| `doxygen-member-index-letters.md` (example project: `doxygen-member-index-letters-example/`) | Doxygen 1.17, 1.18 | the API reference is built with 1.16.1 |
| `gcc-rc27-setw-or.md` (example project: `gcc-rc27-setw-or-example/`) | m68k-amigaos-gcc 16.2-rc27 | `(x & 0xffff0000) \| *p` costs up to 24 cycles more than with rc25; the `BL_SETW`/`BL_SETB` macros are changed to a union form |
| `gcc-rc27-instr-spill.md` (example project: `gcc-rc27-instr-spill-example/`) | m68k-amigaos-gcc 16.2-rc27 | `Instr`'s inner loop spills a pointer (+98 cycles in `bstr.instr`); the loops are reworked |
| `gcc-rc27-lea-split.md` (example project: `gcc-rc27-lea-split-example/`) | m68k-amigaos-gcc 16.2-rc27 | `sym+k` in an address register is built with `move.w #k,An` + `add.l #sym,An` (+12 to +16 cycles against `lea`) in printlib `makelong` and `_doprint` and trackerlib `mt_music` |
| `volamos-trap-code.md` (example project: `volamos-trap-code-example/`) | volamos 0.25.0 | draft, not posted: CPU exceptions (`TRAP #n`, zero divide) are not delivered to `tc_TrapCode`; programs with runtime error checking cannot run under volamos |
| `volamos-spcmp-flags.md` (example project: `volamos-spcmp-flags-example/`) | volamos 0.25.0 | draft, not posted: `SPCmp` leaves the condition codes of `tst.l d0`, the ROM those of the comparison (mirrored); Float comparisons branch the wrong way |
| `volamos-superstate.md` (example project: `volamos-superstate-example/`) | volamos 0.25.0 | draft, not posted: `SuperState`/`UserState` are not implemented; a program that links `environlib` ends at start-up on `--cpu 68010` and up |
| `volamos-math-bitexact.md` (example project: `volamos-math-bitexact-example/`) | volamos 0.25.0 | draft, not posted: `mathtrans` and some `mathffp` results differ from the ROM's in the last bits (`1.5^2`: `2.249999` against `2.25`) |
