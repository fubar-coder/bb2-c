# Review 1

The numbers D1 to D8 are those of the second version of design.md.

2026-12-29, by a Fable agent, of the first version of this change (loops as the
only scopes, a corrected stack pointer after a `Return`). Condensed; the
right-hand column is what the second version does with it.

| Finding | Result |
|---|---|
| Moving the stack pointer up after an ended Gosub can end inside the values of a running `For`, or miss the level that exists | Dropped: a handler ends with its Gosub (D4) |
| errtraplib's single handler and stack pointer cannot represent an outer handler | The runtime owns the chain and registers one dispatch routine (D2) |
| `globfree` hides the local lists as `globalloc` does | Both restore `firstdata` before an error (D6) |
| memlib needs new entries, and the CD's memlib has none | Entry with a target list, limits named (D5, D6) |
| `SetErr` in a SetInt routine compiles and stores a useless stack pointer | Compile error (D7) |
| A damaged list can hang the recovery | Guards of the walk (D4) |
| Unconfirmed rules read as decided | Confirmed by the user or removed |
| Inherited bugs need their own issues | Task 1.4 |
| Cutting the chain at a `SetErr` can drop a live outer handler | Unlink and put on top (D2) |
| `ErrFail` with no stored error | Does nothing, as today (D3) |
| A return address identifies the place of a call, not the call | Said so (D4) |
| Missing tests: `On..Gosub`, `RunErrsOff`, recursion, an error in a handler, the CD's libraries | Tasks 2.1, 3.1, 3.2 |
| Three separate block lists in the compiler | Common stack (D1) |

The reviewer did not find the CD's programs; the statements about them come
from reading `archive/cd`.
