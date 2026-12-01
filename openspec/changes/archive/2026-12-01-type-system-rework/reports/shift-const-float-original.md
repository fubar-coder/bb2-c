# Shift of a constant with a point under a Float destination: the original (2026-11-28)

Measured with corpusrun case --side originals (2.10; 1.95 the same) and the
port f7659772d; summary.txt has all 23 cases, sources/ the test sources.
Original: every shift under a Float destination is "Illegal Operator for
Type" (rf.f=1.5 LSL b, LSR, ASR, LSL 1, b LSL 1, qq LSL b ...); 1.5 LSL b
compiles only under a Quick destination (6; LSR 0.375). Also refused under
.l and .w destinations, where the port compiles it (6).
blitz2.s (1.95): shift rows 14749-14767 (no Float column), doop 9142-9151 ->
illoperr; consttype2 10913-11013 (1.5 is a Float under Long/Float, 16.16
under Quick). Not traced: why w.w=1.5 LSL b is refused (.word -> .quick2,
10953).
Port: rf.f=1.5 LSL b refused as in the original.

## Measured cases

```
## f-lsl-bw rc=4
cell port,cd: compile error: f-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsl-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsl-bw.test.bas: case c: FAILED (alone)
f-lsl-bw.test.bas: 1 case, side originals: FAILED
## f-lsr-bw rc=4
cell port,cd: compile error: f-lsr-bw.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsr-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsr-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsr-bw.test.bas: case c: FAILED (alone)
f-lsr-bw.test.bas: 1 case, side originals: FAILED
## f-asr-bw rc=4
cell port,cd: compile error: f-asr-bw.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-asr-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-asr-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-asr-bw.test.bas: case c: FAILED (alone)
f-asr-bw.test.bas: 1 case, side originals: FAILED
## f-lsl-bl rc=4
cell port,cd: compile error: f-lsl-bl.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsl-bl.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsl-bl.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsl-bl.test.bas: case c: FAILED (alone)
f-lsl-bl.test.bas: 1 case, side originals: FAILED
## f-lsr-bl rc=4
cell port,cd: compile error: f-lsr-bl.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsr-bl.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsr-bl.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsr-bl.test.bas: case c: FAILED (alone)
f-lsr-bl.test.bas: 1 case, side originals: FAILED
## f-asr-bl rc=4
cell port,cd: compile error: f-asr-bl.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-asr-bl.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-asr-bl.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-asr-bl.test.bas: case c: FAILED (alone)
f-asr-bl.test.bas: 1 case, side originals: FAILED
## f-lsl-c1 rc=4
cell port,cd: compile error: f-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsl-c1.test.bas: case c: FAILED (alone)
f-lsl-c1.test.bas: 1 case, side originals: FAILED
## f-lsr-c1 rc=4
cell port,cd: compile error: f-lsr-c1.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-lsr-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-lsr-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-lsr-c1.test.bas: case c: FAILED (alone)
f-lsr-c1.test.bas: 1 case, side originals: FAILED
## f-w-lsl-c1 rc=4
cell orig210,cd: compile error: f-w-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-w-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (f-w-lsl-c1.test.bas:4) failed: rf: expected 9999 ($9C3C004E), actual 4 ($80000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-w-lsl-c1.test.bas: case c: FAILED (alone)
f-w-lsl-c1.test.bas: 1 case, side originals: FAILED
## f-l-lsl-c1 rc=4
cell orig210,cd: compile error: f-l-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-l-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (f-l-lsl-c1.test.bas:4) failed: rf: expected 9999 ($9C3C004E), actual 4 ($80000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-l-lsl-c1.test.bas: case c: FAILED (alone)
f-l-lsl-c1.test.bas: 1 case, side originals: FAILED
## f-q-lsl-c1 rc=4
cell orig210,cd: compile error: f-q-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-q-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (f-q-lsl-c1.test.bas:4) failed: rf: expected 9999 ($9C3C004E), actual 3 ($C0000042), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-q-lsl-c1.test.bas: case c: FAILED (alone)
f-q-lsl-c1.test.bas: 1 case, side originals: FAILED
## f-q-lsl-bw rc=4
cell orig210,cd: compile error: f-q-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-q-lsl-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (f-q-lsl-bw.test.bas:4) failed: rf: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-q-lsl-bw.test.bas: case c: FAILED (alone)
f-q-lsl-bw.test.bas: 1 case, side originals: FAILED
## f-f-lsl-c1 rc=4
cell port,cd: compile error: f-f-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig210,cd: compile error: f-f-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-f-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-f-lsl-c1.test.bas: case c: FAILED (alone)
f-f-lsl-c1.test.bas: 1 case, side originals: FAILED
## f-int-lsl-bw rc=4
cell orig210,cd: compile error: f-int-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: f-int-lsl-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (f-int-lsl-bw.test.bas:4) failed: rf: expected 9999 ($9C3C004E), actual 12 ($C0000044), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
f-int-lsl-bw.test.bas: case c: FAILED (alone)
f-int-lsl-bw.test.bas: 1 case, side originals: FAILED
## q-lsl-bw rc=4
case c, cell port,cd:
  check c v (q-lsl-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  check c v (q-lsl-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig195,cd:
  check c v (q-lsl-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
q-lsl-bw.test.bas: case c: FAILED (alone)
q-lsl-bw.test.bas: 1 case, side originals: FAILED
## q-lsr-bw rc=4
case c, cell port,cd:
  check c v (q-lsr-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 0.375 ($C000003F), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  check c v (q-lsr-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 0.375 ($C000003F), delta 0.001 ($83126F37)
case c, cell orig195,cd:
  check c v (q-lsr-bw.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 0.375 ($C000003F), delta 0.001 ($83126F37)
q-lsr-bw.test.bas: case c: FAILED (alone)
q-lsr-bw.test.bas: 1 case, side originals: FAILED
## q-lsl-bl rc=4
case c, cell port,cd:
  check c v (q-lsl-bl.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  check c v (q-lsl-bl.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig195,cd:
  check c v (q-lsl-bl.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
q-lsl-bl.test.bas: case c: FAILED (alone)
q-lsl-bl.test.bas: 1 case, side originals: FAILED
## q-lsl-c1 rc=4
case c, cell port,cd:
  check c v (q-lsl-c1.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 3 ($C0000042), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  check c v (q-lsl-c1.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 3 ($C0000042), delta 0.001 ($83126F37)
case c, cell orig195,cd:
  check c v (q-lsl-c1.test.bas:4) failed: q: expected 9999 ($9C3C004E), actual 3 ($C0000042), delta 0.001 ($83126F37)
q-lsl-c1.test.bas: case c: FAILED (alone)
q-lsl-c1.test.bas: 1 case, side originals: FAILED
## l-lsl-bw rc=4
cell orig210,cd: compile error: l-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: l-lsl-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (l-lsl-bw.test.bas:4) failed: l: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
l-lsl-bw.test.bas: case c: FAILED (alone)
l-lsl-bw.test.bas: 1 case, side originals: FAILED
## l-lsr-bw rc=4
cell orig210,cd: compile error: l-lsr-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: l-lsr-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (l-lsr-bw.test.bas:4) failed: l: expected 9999 ($9C3C004E), actual 0 ($00000000), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
l-lsr-bw.test.bas: case c: FAILED (alone)
l-lsr-bw.test.bas: 1 case, side originals: FAILED
## l-lsl-bl rc=4
cell orig210,cd: compile error: l-lsl-bl.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: l-lsl-bl.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (l-lsl-bl.test.bas:4) failed: l: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
l-lsl-bl.test.bas: case c: FAILED (alone)
l-lsl-bl.test.bas: 1 case, side originals: FAILED
## l-lsl-c1 rc=4
cell orig210,cd: compile error: l-lsl-c1.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: l-lsl-c1.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (l-lsl-c1.test.bas:4) failed: l: expected 9999 ($9C3C004E), actual 3 ($C0000042), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
l-lsl-c1.test.bas: case c: FAILED (alone)
l-lsl-c1.test.bas: 1 case, side originals: FAILED
## w-lsl-bw rc=4
cell orig210,cd: compile error: w-lsl-bw.test.bas:3: Illegal Operator for Type
cell orig195,cd: compile error: w-lsl-bw.test.bas:3: Illegal Operator for Type
case c, cell port,cd:
  check c v (w-lsl-bw.test.bas:4) failed: w: expected 9999 ($9C3C004E), actual 6 ($C0000043), delta 0.001 ($83126F37)
case c, cell orig210,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
case c, cell orig195,cd:
  no result file
  assertion rc == 0 ((default):0) does not hold: no exit code
  assertion end.case exists ((default):0) does not hold: absent
  assertion end.run exists ((default):0) does not hold: absent
w-lsl-bw.test.bas: case c: FAILED (alone)
w-lsl-bw.test.bas: 1 case, side originals: FAILED
```
