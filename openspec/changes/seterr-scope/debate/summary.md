# How the design was found

2026-12-29. After [review-1.md](../review-1.md) three agents on different models
looked for ways to end a handler with its subroutine without a cost in every
Return. They worked in six rounds, each judging the ideas of the others. They
read code, counted cycles by hand and searched sequences of up to 8 statements
on the host. Nothing was built or run on an Amiga.

| Idea | Verdict |
|---|---|
| A check in every Return | Rejected by the user: every Return pays |
| The list of Gosubs also without checking | About 124 cycles per call and Return instead of 36 |
| The saved return address as the only test | The same Gosub run again looks like the earlier call |
| A sum over the stack from the call to the main program | Never starts a handler on a wrong stack; the same Gosub run again stays a gap |
| A second return address pushed by SetErr | Moves A7, needs new forms of Pop Gosub and a list entry with checking |
| A NOP behind every Gosub, skipped by the changed return address | Data behind a Gosub moves; the compiler must know of a SetErr before the first Gosub |
| A table with one jump per Gosub | Works; larger, and grows with the number of Gosubs |
| **The return address replaced by a routine** | Signed by all three, together with the sum |

That form, with the records in linked blocks (the user's idea), became the third
version of this change. [review-2.md](../review-2.md) found its rules
incomplete, and the user rejected it as too complicated. Two ideas of the user
led on: lists of Gosubs as soon as a program uses `SetErr`, and a Gosub as a call
with one parameter that keeps the old handler. Both need a second pass, which
the compiler can already do.

**Round 7** examined them. All three agents found the idea sound and the
comparison by stack pointer too weak at an error:

| Form | Without checking | With checking | Verdict |
|---|---|---|---|
| The Gosub saves the handler and marks the boundary (Sonnet) | 68 cycles, 4 bytes of stack | 68 cycles | Works; shifts parameters of assembler |
| One chain of Gosubs and handlers (Opus) | 64 cycles, 4 bytes of stack | none | Works; shifts parameters of assembler |
| **A test in the Return (Fable)** | 32 cycles, no stack | 32 cycles | Chosen by the user |

**Round 8** ([brief](round-8-brief.md), [Opus](round-8-O.md),
[Sonnet](round-8-S.md)) attacked the chosen form. Both: it holds with changes.
Opus' model ran 32.5 million programs without a handler on a wrong stack. The
changes are in design D1 to D7. Newer than round 8 are the rule for `End SetErr`,
the empty `SetErr` and the data kept from the first pass.

The reports of rounds 1 to 7 lay in `/tmp` and are lost. The models of round 8
are in `sim/`.
