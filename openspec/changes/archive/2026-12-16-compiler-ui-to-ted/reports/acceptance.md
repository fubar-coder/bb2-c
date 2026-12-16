# Acceptance of compiler-ui-to-ted

On 257a16103, a clean rebuild without warnings, compared with 2b5fc2afc
(release 2.10-c2, before the change began), no `PREV_INTENDED`:

| Preset | Result |
|---|---|
| `host` | 263 of 263 |
| `all` (`TED_AB_FULL=ON`) | 3353 of 3353 |
| `bug-orig` | 19 of 26 fail on purpose, no BROKEN or DIFFERS |
| `originals` | 1959 of 1961 |
| `site` | 24 of 24 |

The two of `originals` run the CD's libraries: `utillib-taskname-a6` (#1337),
and `palettelib-stopcycle-cycon`, where the original is expected to hang at
the end of the program and ended normally; repeated, its result varies.

| Bytes | 2b5fc2afc | 20d2e448f |
|---|---|---|
| `ted`, file / a4 area | 270,532 / 52,752 | 271,728 / 50,808 |
| `blitz2-compiler`, file / a4 area | 235,480 / 33,376 | 215,172 / 22,176 |
| `tedstub-c`, file / a4 area | 204,124 / 36,104 | 190,484 / 27,272 |

Free memory after CREATE EXECUTABLE on the 1 MB A500 (`memory_a500`), the
port against the original: -8 bytes (memsrc), +256 bytes (zombies); the limit
is -512.
