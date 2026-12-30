# Review 2

The numbers D1 to D7 are those of the third version of design.md, which has been
replaced since ([debate/summary.md](debate/summary.md)).

2026-12-29, by a Fable agent, of the third version of this change (replaced
return address, records in linked blocks). It read the code and searched random
sequences of statements in a host model, 180,000 per variant; nothing ran on an
Amiga. Verdict: the idea holds, the rules as written did not.

| Finding | Result |
|---|---|
| `ClrErr` and block ends did not remove ended records first; a Return could go to an old address | Every operation does (D2) |
| A `Pop For` before the loop's `SetErr` leaves the handler registered | Compile error (D2; user) |
| After `Goto` out of a `For` the return address is not at its computed place | With checking from the list of Gosubs; without it "unknown", no search (D3; user) |
| The cleanup routine's rule failed for records without a slot | By the stored stack pointer (D3) |
| Only three paths restored the slot | Every path does (D3) |
| The CD's errtraplib loads its stack pointer before the runtime runs | Registered at every `SetErr` (D5) |
| `ErrFail` when its record is gone was not defined | Pointer to the record; the innermost live handler (D4) |
| Tasks missing for the hook, the CD's libraries and SetInt | Tasks 3.4 and 3.5 |

It could not break: `Pop Gosub` with `clr.l`, which makes a checksum unnecessary;
the depth rule for re-entry, siblings and `Pop` from an inner block; the cleanup
routine for all forms of Return.
