# Contradictions with `memlib-object-allocator` and `string-memory-management` (task 6.4)

For the user to decide; nothing here is resolved. Compared with D5 to D7 of
[design.md](design.md), `libs/acidlibs/memlib.c`, `libs/seterrlib/seterrlib.c`
and `seterrargs` (`programs/blitz2/src/libcall.c`). `M/` stands for
`openspec/changes/memlib-object-allocator/`, `S/` for
`openspec/changes/string-memory-management/`. The offsets of the sized entries
(24 and 28) are corrected in `M/proposal.md` and the spec; they are not listed.

## 1. Abandoned strings are no longer in local lists

- `S/design.md:52-55`: extend the unwind of #1466 "to release strings owned by
  abandoned calls, including parameter copies, before their storage goes away".
  `S/proposal.md:55-57` expects no change to the guarantees of
  `libs/local-memory`.
- Recovery: `start` of seterrlib sets the stack pointer to the handler's first
  and then calls `release`, which only walks memlib's local lists; "nothing of
  the procedures the error has left is read" (`libs/acidlibs/memlib.c`,
  `release`; D6, `design.md:362`). seterrlib's records know no frame of an
  abandoned call. A string taken from the object allocator and kept only in a
  variable of an abandoned call is not freed, although the delta of
  `libs/local-memory` asks that the local memory of every procedure the error
  left is freed.
- Proposal: keep the owned strings findable from the local list of their call
  (a list that `release` can walk without reading the abandoned stack), and
  decide this in `S/` before its design of the cleanup is built.

## 2. The handler gets the string base of the program's start

- `S/design.md:106-111` and `:138-146`: a growable arena that moves to a new
  buffer, the old one kept until the evaluation ends. `S/design.md:55-56`:
  "Recover the handler's saved builder state".
- D7 (`design.md:451-455`, `seterrlib.c`, `recinit` and `start`): no state is
  saved per handler; the value of strings1lib's variable is taken once at the
  program's start and written back into it and into a3.
- After a growth the handler would use the old buffer. An error also abandons
  the evaluation that would release the retired buffers and the views above the
  root view.
- Proposal: the string runtime gives `start` the current base (an entry or a
  variable that moves with the arena) and resets itself to the root view there,
  releasing retired buffers; drop "saved builder state".

## 3. Surviving local lists do not exist at a handler

- `M/design.md:518-527`, `M/proposal.md:19-22`,
  `M/specs/libs/object-memory/spec.md:472-475` and `:493`, `M/tasks.md` 4.6a:
  the runtime chooses a target list; "surviving" frames and locals stay usable,
  "including those allocated after handler installation".
- A handler stands in the main program only, and `release` is called with 0 as
  the list to keep (`design.md`, D6; `seterrlib.c`, `start`): every local list
  goes, and only the global list survives.
- Proposal: say that every procedure's list is abandoned, and drop the
  surviving locals from the texts, the scenario and task 4.6a.

## 4. "Out of Memory!" without a handler, and how memlib knows of one

- `M/design.md:525-533` and `M/proposal.md:19-22` keep global chains and sized
  objects on exhaustion. `M/design.md:532-533` leaves unhandled errors to "the
  runtime reporting and termination path".
- memlib's `err1` frees all blocks, global ones included, when no handler will
  take the error; it asks the routine that seterrlib registers through
  `setlive` (membase + 20), and memlib's init clears the pointer
  (`libs/acidlibs/memlib.c`, `err1`, `codeinit_c`; D6). The plan names neither
  the question nor the two cases.
- Proposal: add both cases to `M/design.md` section 6 and the spec, with what
  `err1` does to the 64 chains, the pools and the sized objects when no handler
  takes the error.

## 5. Returning the empty pools on exhaustion

- `M/design.md:528-530` and `M/specs/libs/object-memory/spec.md:476-477`: on
  legacy exhaustion all empty pools, "including ... pools emptied by the
  unwind", go back to Exec before the handler runs.
- The unwind is `release`, called by seterrlib after the trap of `err1`. Its
  one argument is the list to keep; it is not told whether the error was
  exhaustion, and `err1` has run before the local slots become free.
- Proposal: `err1` notes the exhaustion and `release` returns the empty pools
  at its end, or `release` always returns them.

## 6. SetInt routines

- `M/design.md:422`: the protection "covers task calls only. It does not enable
  interrupt callers." `M/design.md:454-458` changes `freelast` and its slot
  returns under `Forbid`/`Permit`.
- A SetInt routine may call a procedure with a local list while the program is
  in `newmem`, `freelast`, `globalloc` or `globfree`: memlib writes the list
  headers in an order that keeps them intact (#1474, `libs/acidlibs/memlib.c`,
  the comment on the buckets; test `regression/memlib-headers-interrupt`). The
  plan names neither the rule nor the test. With pooled blocks, a local string
  in such a procedure would change pool state that `Forbid` does not protect
  from an interrupt.
- Proposal: take the write order of #1474 and its test into `M/` as a
  requirement, and decide what a local allocation in an interrupt gets (for
  example always Exec, as today).

## 7. The room left under 4 KiB

- `M/proposal.md:109-111` and `M/design.md:623-624`: 416 bytes are left for
  error recovery and forced cleanup.
- `M/design.md:781-783`: memlib with the recovery has 976 bytes (measured so in
  this build), and 360 of the 416 remain.
- Proposal: use 360 in `M/proposal.md`.
