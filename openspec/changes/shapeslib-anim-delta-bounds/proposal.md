# Proposal

## Why

Issue #1193 (bug-orig, memory): `LoadShape` of an ANIM5 file applies the ops of each DLTA column without a check against the frame's height. An op past the last row writes into the next plane, and from the last plane on it writes behind the shape's data. A missing or short DLTA is read as $FF bytes (`iffbyte` gives -1 at the end of the data): up to 255 ops of up to 127 rows per column, far behind the data. A valid DLTA stays inside the frame, so the bug needs a broken or hand-made file. It overwrites memory, so it is D-021 class (b) and gets its own fix. The user chose option (a) on 2026-12-02 (`decisions/tasks/decisions.md`, "#1193: a DLTA op past the frame is skipped (a)"). Test `tests/bug-orig/libs/shapeslib-anim-delta-bounds` is REPRODUCED today.

## What Changes

- **`libs/acidlibs/shapeslib.c`, `doshload_`, the delta loop:**
  - Each DLTA column is bounded by the frame's height. A skip moves the row. A unique-bytes op or a run writes only rows inside the frame. An op, or the part of an op, past the last row writes nothing, but its bytes are still read, so the following columns stay in step with the data.
  - When the data ends inside a frame's DLTA (`iffbyte` reports the end), the frame is made again from the frame it was copied from. A short DLTA therefore leaves the frame unchanged, and nothing else of that DLTA is applied.
  - When a frame has no DLTA (`ifffind` finds none before the end of the data), the frame stays the copy of the frame it was made from.
  - In both cases the load ends after that frame: the data has ended.
  - The `BUG(orig) (#1193)` notes (head comment and delta loop) become `Fixed (#1193)`.
- **Test** `tests/bug-orig/libs/shapeslib-anim-delta-bounds`:
  - `fixed-orig = 1193` in its `.test.toml`; the `[deviations."libs=cd"]` section stays as the record of the original's value.
  - New cases, each with its own generated ANIM: a run (op 0) past the last row, unique bytes that start inside the frame and run past it (the rows inside are written), a skip past the last row followed by an op, a short DLTA (the file ends inside the ops), and a frame without a DLTA.
- **Docs:** a kind-F row in `docs/libs/deviations.md` next to the shapeslib ANIM rows (#265, #266, #1072).
- **Commit:** one fix commit with code, test and deviations row, naming the changed results, with the line `Fixes #1193`.
- **Coordinator steps** (not part of the fix commit): the site row, the row in `site/data/fixoverview.yaml` (proposed severity 5, topic "Graphics"), the label `fixed-in-port`.

## Capabilities

### New Capabilities
- `libs/shape-anim-loading`: how `LoadShape` applies the delta frames of an ANIM, starting with the bounds of a DLTA and the handling of a short or missing DLTA. The earlier ANIM fixes (#265, #266, #1072, #1166) are recorded only in `docs/libs/deviations.md` and their tests; they are not moved into this spec.

### Modified Capabilities
(none)

## Impact

- Code: `libs/acidlibs/shapeslib.c` only. iffiolib already reports the end of the data (Z clear, d0 = -1) for `iffbyte` and `ifffind`, so it does not change.
- Tests: `tests/bug-orig/libs/shapeslib-anim-delta-bounds.*`, with new `.anim.spec` files next to it.
- Docs: `docs/libs/deviations.md`.
- Changed results, named with `-DPREV_INTENDED` and in the commit message:
  - shapeslib's library file in every variant that has it;
  - the executables that link `LoadShape`.
  - Every other result stays byte-identical.
- A valid ANIM loads as before. The checks run once per DLTA byte during the load, not while a program draws.

## Not in scope

- A DLTA that ends before its plane offsets but is followed by other chunks: its ops are read from the next chunk's bytes. With the bounds of this change that gives only a wrong picture, which D-021 class (b) leaves without a fix of its own. Bounding the ops by the chunk length is not part of this change.
- A frame without a DLTA in the middle of a file: `ifffind` then finds the next frame's DLTA. That gives a wrong picture too, not a memory fault.
- More than 8 planes. `planeoffs` has 8 entries, but `LoadShape` does not refuse a BMHD with more than 8 planes, and the ANIM loop reads `depth` plane offsets into it. This is a new finding, to be checked and filed separately: it is not part of #1193.
