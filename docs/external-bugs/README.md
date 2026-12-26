# Bugs in tools we use

Bugs found in third-party tools while working on this repository, with
a reproduction and their effect here. A report that is filed upstream
names its URL at the top.

| File | Tool | Effect here |
|---|---|---|
| `doxygen-member-index-letters.md` (example project: `doxygen-member-index-letters-example/`) | Doxygen 1.17, 1.18 | the API reference is built with 1.16.1 |
| `volamos-spcmp-flags.md` (example project: `volamos-spcmp-flags-example/`) | volamos 0.27.0 | draft, not posted: `SPCmp` leaves the condition codes of `tst.l d0`, the ROM those of the comparison (mirrored); Float comparisons branch the wrong way |
| `volamos-superstate.md` (example project: `volamos-superstate-example/`) | volamos 0.27.0 | draft, not posted: `SuperState`/`UserState` are not implemented; a program that links `environlib` ends at start-up on `--cpu 68010` and up |
| `volamos-math-bitexact.md` (example project: `volamos-math-bitexact-example/`) | volamos 0.27.0 | draft, not posted: `mathtrans` and some `mathffp` results differ from the ROM's in the last bits (`1.5^2`: `2.249999` against `2.25`) |
| `gcc-rc29-regparm-fixed-register.md` (example project: `gcc-rc29-regparm-fixed-register-example/`) | m68k-amigaos-gcc 16.2-rc29 | draft, not filed: `-mregparm=4` passes the 4th pointer argument in `a3` although it is fixed (`-ffixed-a3`); the caller clobbers it. The libraries use `-mregparm=2` or `3` only |
| `gcc-rc29-pcrel-68000.md` (example project: `gcc-rc29-pcrel-68000-example/`) | m68k-amigaos-gcc 16.2-rc29 | draft, not filed: `-mpcrel -m68000` calls with `lea f(pc),An` + `jsr (An)` (+6 cycles, +2 bytes, a register) and reads jump tables through a `lea`; the libraries are built without `-mpcrel`. The "unable to find a register to spill" with `-mregparm=3 -mpcrel` in 2dlib `b_floodfill2_c` is a consequence (register-starved code, reduced in the same report), not a separate report |
| `gcc-rc29-regparm-stack-entry-named.md` (example project: `gcc-rc29-regparm-stack-entry-named-example/`) | m68k-amigaos-gcc 16.2-rc29 | draft, not filed: with `-mregparm-stack-entry` a function whose arguments are all in named registers (`__asm("d0")`, the Blitz entries) gets a stack entry that loads nothing, without a warning; intended by gcc (every caller passes named registers in them), but the manual says the entry loads the registers. A C caller needs the declaration with the register names |
| `amiberry-savestate-guest-asleep.md` | Amiberry 8.6.0 | draft, not posted: rarely, a state saved over IPC is bad, the waiting Amiga program never goes on after loading it (one state file, 32 of 32 loads, also in 8.5.0); the emulator tests save again or boot cold |
