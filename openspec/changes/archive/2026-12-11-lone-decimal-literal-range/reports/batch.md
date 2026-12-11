# Batch run (task 4.1)

2026-12-11 at 433cd003e, against the prev build of 06fdd7960 (the parent
of the round's first commit; 2.2's list together with those of #1347 and
#1348, 30 entries), clean rebuild (`--clean-first`), 0 warnings.

* `ctest --preset all`: 3263/3263; `compiler-lone-decimal-beyond-long`
  FIXED.
* `ctest --preset bug-orig`: 7/27; the 20 open tests REPRODUCED (the 19
  before and compiler-wend-back-word, #1365), none newly FIXED.
* `ctest --preset originals`: 1916/1920: #1337 (known); three library
  tests failed under load and pass alone (blitzoslib
  addbox_string_narrow, seriallib closeserial_abortio, rianimlib
  chunk_signed_compare).
* `ctest --preset site`: 24/24.

`blitz2-compiler`: 222,168 bytes before 2.2, 223,352 after.
