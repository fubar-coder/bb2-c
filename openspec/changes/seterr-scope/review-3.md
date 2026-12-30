# Review 3

2026-12-30, by a Fable agent without earlier part in the work, of the fourth
version of this change (a test in the Return). Verdict: sound with changes; the
records, the test in the Return and the removal at a `Goto` held, the rules newer
than round 8 did not.

| Finding | Result |
|---|---|
| A1 The empty `SetErr`: two requirements contradicted each other | It changes programs on purpose, named (D4) |
| A2 `ErrFail` in a subroutine of a handler could loop without end | New rule (D5) |
| A3 Where a loop's removal stands was not said | At its exit (D2) |
| A4 `Goto` out of a `For` that keeps nothing on the stack | Counts as open in both modes, by the user's rule (D2) |
| B1 "Its record" was not defined enough | Among the records of the own call (D5) |
| B2 Behind `Pop Gosub` the text acts on the caller's handlers | Limit |
| B3 A block can end inside a handler that began behind it | Compile error (D1; user) |
| B4 Old messages | Limit |
| B5 Init, direct mode, `Default`, tests | D2, D7, tasks 3.2, 3.3, 3.6 to 3.8 |

For A2 and B1 the review proposed to find the handler by its address among all
records. A random search afterwards (`debate/sim/rethrow.py`)
found programs with recursion where that takes the record of another call, some
of them without end. The rules in D5 take the own call inside a handler and the
newest record with a message elsewhere; they showed no difference from the
reference.

Confirmed: `drop` in all forms of Return and Pop Gosub; the `Goto` removal in
275,000 simulated runs without `Pop Gosub`; the condition for the tests; that a
pass can be repeated.

Unproven until the emulator runs: the 68000 code (1.1), the system stack range on
Kickstart 1.3 and in Blitz mode (1.3), the entry for the CD's errtraplib (1.2),
equal numbering in both passes (2.1), memory and string base (D6, D7).
