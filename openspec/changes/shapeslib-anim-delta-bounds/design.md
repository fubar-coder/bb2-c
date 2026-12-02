# Design

## Context

See proposal.md, Why. The delta loop of `doshload_` (`libs/acidlibs/shapeslib.c`, after the "DLTA" `ifffind`) reads, for each plane, its offset from `planeoffs`, skips to it, and then works through `ebwidth` columns. Each column is a count of ops; each op is a skip (`op` 1..127 rows), unique bytes (`op` with bit 7: `op & 127` bytes, one per row), or a run (`op` 0: count, value). `dst` advances by `ebwidth` per row and is reset to the column's start after the column. There is no row counter. iffiolib's `iffbyte` and `ifffind` report the end of the data with Z clear and d0 = -1 (`iffiolib.c`, `byte_`, `ifffind_c`); `IJSRZ` gives the Z flag to C. Before the DLTA, `copyshape2(source, next)` makes the new frame a copy of the frame its interleave names (#1166).

## Goals / Non-Goals

**Goals:**
- No write outside the frame's own plane, for any DLTA.
- Option (a) of the user's decision: an op past the last row is skipped; a short or missing DLTA leaves the frame unchanged.
- A valid ANIM gives the same frames as before.

**Non-Goals:**
- Bounding the ops by the DLTA chunk's length, and finding a missing DLTA in the middle of a file (proposal, Not in scope).
- More than 8 planes (a separate finding).

## Decisions

1. **A row counter per column, not an address bound.** Each column keeps the row it is at (0 at the column's start). A skip adds its count. A unique byte or a run byte is written only while the row is below the frame's height, and the row and `dst` advance in either case. Alternative: compare `dst` with the end of the plane. The row counter needs no pointer arithmetic on the shape layout, and it also covers the last column of a plane, where the end of the plane is not the end of the column. A skip that leaves the frame therefore turns every later op of that column into reads only.
2. **Read the bytes of a skipped op.** The bytes of unique-bytes ops are read and dropped, so the stream stays in step and the next column starts where the DLTA says. Alternative: stop the column at the first op past the frame. That would need the remaining op lengths anyway to find the next column, so reading on is the simpler form of the same thing.
3. **The end of data: make the frame again from its source.** Every `iffbyte` of the delta loop is called with `IJSRZ`. At the end of the data, the loop leaves the frame, and `copyshape2` copies the frame's source (the same one as before the DLTA, kept in a local) into it again. Then the load ends, at `skipanim`, which closes the file. Alternative: buffer the frame's ops and apply them only when the DLTA is complete. That costs memory of unknown size per frame. Copying again uses the existing routine, and the end of the data happens at most once per load.
4. **A missing DLTA.** The DLTA's `ifffind` is called with `IJSRZ`. When it fails, the frame stays the copy, and the load ends the same way. The copy was made before the find, so nothing needs to be redone.
5. **Cookie.** In both end cases, the frame gets its cookie as a complete frame does (`autocook`), so a frame that stays a copy has a valid cookie.
6. **Test:** the existing case stays and must come out FIXED; each new case gets its own generated `.anim.spec`, staged under its own name in `files = […]` of the `.test.toml`. The `[deviations."libs=cd"]` section is extended with the original's value for every new case that the original survives. A case in which the original writes behind the data runs only where the test model allows it. Following the earlier shapeslib tests (`shapeslib-loadshape-depth-zero`), these cases are under the inject guard: the cell `libs=cd` declares the failure, or the case is limited to the port's libraries. Which of the two is decided when the case is written, by what the original actually does in the emulator; nothing is assumed.

## Risks / Trade-offs

- [Risk] The row counter changes the loop of a valid ANIM → Mitigation: the existing ANIM tests (`shapeslib-anim-xor`, `shapeslib-loadshape-anim-interleave`, `shapeslib-anim-frames-maximum`) must stay green, and their files have DLTAs that fill whole columns.
- [Risk] A test case that runs the original past the shape's data crashes the emulator run → Mitigation: the inject guard or a deviation cell, as in Decision 6; the short-DLTA case is written so that the original's run is bounded (one column, few ops) where possible.
- [Trade-off] A frame whose DLTA is short loses the ops before the end, which were valid. That is what option (a) says: the frame is left unchanged.
