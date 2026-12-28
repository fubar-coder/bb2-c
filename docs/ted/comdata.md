# comdata and callbacks: the original's register interface

The interface between the original compiler (`blitz2.s`) and the original
TED (`ted.s`), as the original programs use it. In the port only
`tedstub` (`shared/edstub/`, the headless editor that the original
compilers load as `blitz2:ted`; `start.c`, `comdata.c`) and the original
compilers themselves speak it. TED-C has no comdata table, no register
entries and no callbacks: the port's compiler is linked into `ted`, TED
calls the functions of `programs/blitz2/src/b2api.h` and the compiler those
of `b2host.h`, far fewer than the table has entries, because the dialogs,
the COMPILER menu and the run of the program are TED's; the structure is in
[architecture.md](../architecture.md) section 1.2, what takes the place of
each entry in the last column of the table below. Source: `ted.s` (lines
below), [architecture.md](../architecture.md) sections 3.2 and 3.3, the call sites in `blitz2.s` (CD source).

## 1 Mechanics

* An entry is called as `move.l comdata,aX / move.l off(aX),aX / jsr (aX)`;
  the registers are those of the original routine, which saves some of
  them and destroys others (columns "Output / destroyed").
* The callbacks of the compiler (`edstruct`, section 3) are called by TED
  with the registers of the original (`extmenu`, `loadxtra`, `savextra`).
* `tedstub` has every entry as a register stub that saves all registers
  except the results (`REGSTUB`, `shared/edstub/start.c`), calls its
  handler in `shared/edstub/comdata.c` (which uses the headless editor's
  `services.c`) and returns the result in the registers the original
  compiler reads.

## 2 comdata (TED → compiler)

"Output / destroyed" is what the original routine leaves in
registers and flags; "Used by blitz2" is what the call sites in
`blitz2.s` read afterwards; the last column says what takes its place
in the port: the call of `b2host.h` the compiler makes, or "–" and who does
it.

| Off. | Routine (ted.s) | Input | Output / destroyed | Used by blitz2 | In the port |
|---|---|---|---|---|---|
| −8 | `screenclose` 4895 | – | d0/d1/a0/a1/a6 destroyed | nothing (1609) | – (TED's `run_show`) |
| −4 | `screenopen2` 4661 | – | d0… destroyed (the result of `screenopen` is discarded) | nothing (1664) | – (TED's `run_hide`) |
| 0 | `openreq` 3580 | a0 = requester template | tail `bra pointeron`: d0 = leftover of `DrawBorder` (undefined; failure → `outmem`, never returns with 0), a6 = IntuitionBase | nothing (1973, 2538, 4586, 15170, 15489, 15747, 15987) | – (TED's dialogs, `uiopen`) |
| 4 | `closereq` 3643 | – | saves d0-d1/a0-a2/a6 itself | nothing (2471) | – (TED's STOP window) |
| 8 | `getinput` 5845 | – | d7.l = event (−1 gadget, −2 menu, −3/−4 mouse, key), d6.w = gadget ID/menu number (upper word stays), Z=0; a6 = exec, a0-a2/d0/d1 destroyed | d6.w, d7.w (`cmp #-1,d7`, `cmp #1,d6`) | – (TED's dialogs; `host_buffers` for 1979) |
| 12 | `error` 3511 | a0 = text | d7 saved; d6 = 1, otherwise destroyed | nothing (7667 saves d7/a6 itself) | `host_message` |
| 16 | `detokallz` 2670 | – | destroyed | – (v1.95 does not call) | – |
| 20 | `tokall` 2648 | – | destroyed | – | – |
| 24 | `ezfreq` 3502 | a0 path, a1 name, a2 title | d0 = name/0, Z=1 on 0 (requester ends with `move.l`), a3 = `reqstruct+12` (address; filerequest+36 saves d1-a6) | Z (`beq`), d0 (1526, 1564, 4127) | – (TED asks for the names) |
| 28 | `refgads` 2629 | a0 gadget, d0.l count | `jmp refreshglist`: d0/d1/a0/a1 destroyed, a1 = req_window, a2 = 0, a6 = IntuitionBase | nothing; 15510/15628 call three times via a5 (preserved) | – (TED's dialogs) |
| 32 | `getinput2` 5833 | – | nothing there: d7 = 0, Z=1; otherwise like `getinput` (Z=0 if understood) | d7.l (`tst.l d7`), d6.w (2832, 15187) | – (`host_stopped` for 2832) |
| 36 | data `combitmap` | | | the bitplane of the progress bar | – (the compiler draws no bar itself, `host_progress`) |
| 40 | data `myscreen` | | | | – |
| 44 | data `extint` | | IntuitionBase | `int` | – (the compiler calls nothing of Intuition) |
| 48 | `colors` 4940 | – | destroyed | – | – |
| 52 | `halfcolors` 4917 | – | destroyed | – | – |
| 56 | `tokone` 2636 | a0 = line (0-terminated) | tokenised in place; d5 = length (`tokit2`), a1/a2 … destroyed; a line of 32768 bytes or more: `rts` without `tokit2` (d5 unchanged) | nothing (3841) | `host_tokenise` (direct mode) |
| 60 | `openio` 2548 | – | failure: d0 = 0, Z=1; success: d0 and CCR of `WBenchToFront`, a6 = IntuitionBase | nothing (1697) | – (TED's `run_openio`) |
| 64 | `closeio` 2597 | – | destroyed | nothing (1722) | – (TED's `run_closeio`) |
| 68 | `actgad` 2409 | a0 gadget | d0 = `ActivateGadget` result | nothing (15176) | – (TED's dialogs) |
| 72 | `pointeron` 209 | – | saves a0-a1/d0-d3/a6 | – (blitz2 1490 `jmp`) | `host_phase` (`B2PHASE_END`) |
| 76 | `sleepon` 223 | – | saves a0-a1/d0-d3/a6; the path "already active" destroys a0/d0 via `makemenus` | – (1494) | `host_phase` (`B2PHASE_LOADING`, `B2PHASE_PASS`) |
| 80 | data `mywindow2` | | | | – (the width for the progress bar: the argument `columns` of `b2_compile` and `b2_writeexe`) |
| 84 | data (gadget address) | | | | – |
| 88 | `extalloc` 3049 | d0 size, d1 flags, a6 of the caller (`jsr allocmem(a6)`) | d0 = memory, Z=0; failure: `closereq` + `outmem` (does not return) | d0 (`doallocmem` 3379 = `jmp`) | – (the port's compiler allocates itself) |
| 92 | data `bmapmul` | | bytes per bitplane row | 1939, 2546 | – |
| 94 | data `req_window` | | the requester window (its UserPort signals the STOP gadget, architecture.md 3.8) | 1939, 2546 | – (TED's STOP window) |

Offsets from 98 on do not exist in the original table. `tedstub`'s table
has two of its own for tests of the original compilers:

* 98 the marker `'TEDp'` ($54454470) and 102 `progress`
  (`edstub_set_progress`, job option `progress=on`; `d0.w` the bar, `d1.w`
  the byte column). An original compiler does not read them (#980, the racing
  stripe). The port's compiler calls `host_progress` (b2host.h) in every
  host; TED draws the cell in plane 0 of its screen
  (`programs/ted/src/screen.c`), the headless host writes it to its log
  (`shared/edstub/services.c`).
* 106 the marker `'TEDm'`, which `tedstub` keeps 0: no out of memory
  addition (the port's compiler returns out of memory as a status,
  `B2_NOMEM` of b2api.h, and the host shows it, D-040).

Offsets asserted in `shared/edstub/comdata.c`.

## 3 Callbacks (TED → compiler)

| Callback | ted.s | Original |
|---|---|---|
| `menurout` | 1542 `extmenu` | `lsr #4,d6`, a5 = `firstitem`, d7.w = `numlines`, a4 = `thisitem` (handler convention); d0.w back (−1/−2/line) |
| `cleanup` | 2771 `doclean` | `jsr (cleanup)`, all registers saved |
| `loadxtra`/`savextra` | 710/795 | d7 = handle, a6 = DOSBase, a5 = routine |
| VBlank `myint` | 306 | `is_Code`: a1 = is_Data, return d0 = 0 (Z=1) |
| `outside` / `.tomain` / `edstart` | 24/87/136 | hunk offset 4 (init), the main loop with a0 = the file name, the start of TED alone (offset 0) |

In the port `loadxtra` and `savextra` are `b2_loadxtra` and `b2_savextra` of
`programs/blitz2/src/b2api.h`, `extmenu` calls TED's own COMPILER menu
(`programs/ted/src/compui/compmenu.c`); TED has no start of its own
(`docs/ted/deviations.md`, the row `edstart`).
