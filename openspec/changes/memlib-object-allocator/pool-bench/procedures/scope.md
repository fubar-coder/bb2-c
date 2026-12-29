# Procedure lists and string work area setup

Two independent changes affect procedure calls. Keeping the stack of
local lists private saves about 206 cycles in a typical nonempty call.
Removing a redundant pair of calls in a string function saves a further
681 cycles in that function. The second saving depends on which
procedure first brings in the string work area.

## Cost of the local list stack

[Current and Short](README.md) are the original port and the faster of
the previous pool prototypes. Private adds `PRIVATE_FRAMES` to Short in
[legacy.c](legacy.c). It uses the same fixed global pointer and shares
pools, reserves and the global list under the same protection. Only the
program task uses the local stack and its buckets. No other tasks or
error handlers ran in the timing workloads.

- `newmem` needs no task exclusion to push a private frame.
- `freelast` removes the frame without task exclusion. An empty list
  needs no further work on the common path. For a nonempty list Short
  already combined removal and the first release. Private still protects
  each slot return, including the first one.
- The [linked code](build.cmake) shrank from 2,496 to 2,420 bytes.
  Code generation, branches and register saves also change. The measured
  differences cannot be derived by multiplying the isolated cost of
  `Forbid` and `Permit` by a call count.

Cycles per invocation, three boots per machine and program. Savings
compare Short with Private using the regular compiler in both cases.

| Case | Standard current | Short | Private | Saved vs Short | Chip current | Short | Private | Saved vs Short |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `pstr` | 7,269.8 | 5,609.7 | 5,402.0 | 207.7 | 8,333.7 | 5,834.8 | 5,627.8 | 207.0 |
| `fstr` | 7,344.7 | 5,682.4 | 5,476.5 | 205.9 | 8,411.3 | 5,908.4 | 5,701.6 | 206.7 |
| `pgrow` | 9,957.9 | 8,168.7 | 7,962.0 | 206.7 | 11,595.6 | 8,411.0 | 8,204.8 | 206.1 |
| `rec20` | 5,094.3 | 4,130.3 | 3,905.0 | 225.3 | 5,216.1 | 4,449.6 | 4,225.4 | 224.2 |
| `local16` | 3,583.5 | 3,345.2 | 3,138.7 | 206.5 | 3,343.2 | 3,353.2 | 3,147.2 | 206.0 |
| `numbers` | 532.5 | 534.4 | 534.3 | 0.1 | 534.4 | 534.4 | 534.4 | 0.0 |
| `four` | 12,735.5 | 9,083.6 | 8,879.9 | 203.7 | 12,209.9 | 9,441.4 | 9,233.6 | 207.8 |
| `scratch` | 3,050.1 | 3,681.1 | 3,306.5 | 374.6 | 3,050.7 | 3,679.5 | 3,306.7 | 372.8 |
| `store` | 6,793.7 | 7,190.9 | 6,611.0 | 579.9 | 6,564.0 | 7,207.9 | 6,626.2 | 581.8 |
| `join` | 7,564.2 | 5,902.4 | 5,693.9 | 208.5 | 8,399.2 | 6,128.3 | 5,923.0 | 205.3 |
| `wide` | 9,747.6 | 7,912.9 | 7,708.1 | 204.8 | 9,977.4 | 8,042.6 | 7,836.7 | 205.8 |
| `step` | 16,946.8 | 15,366.2 | 15,159.8 | 206.4 | 17,752.5 | 15,616.2 | 15,411.0 | 205.2 |

All six standard runs of `bproc` and `brec` passed the perf budgets.
The Chip-only `local16` median is 3,147 cycles against a 3,380 limit.
The [counters](scope-traffic.tsv) match Short in every case on both
machines. The repeated `local16` loop makes no calls to AllocMem,
TypeOfMem or FreeMem after warmup.

## Which state can be private

In [the existing port](../../../../../libs/acidlibs/memlib.c),
`globalloc` and `globfree` traverse the local chain and temporarily replace
`firstdata`. That is incompatible with a private stack. The prototype
captures the global header at initialization instead. Changing the top
frame or recycling a higher bucket does not change the global header.
At program level the local allocation entries still target that shared
header. Its block list needs protection even then.

The [recording callback](../../../../../libs/acidlibs/brexxlib.c)
runs on the input device task. In the measured revision it calls
`globalloc(22)` and immediately copies an event into the result.
A 22-byte event plus eight bytes of
legacy metadata competes with the program for 32-byte slots. A private
stack does not make the pool private. The allocator plan keeps these
legacy calls and gives them direct access to the shared global header.

In a separate A500 check, Private with the unchanged library matched
the expected [t101_brexx](../../../../../tests/corpus/tests/t101_brexx.bas)
output with runtime checks both on and off. This exercises synchronous
tape creation, saving and loading. Neither this test nor the timing
runs exercised live recording or forced an allocation failure.

There is also a failure path. The current `err1` can release lists and
buckets. If invoked from the callback, a program suspended inside
`newmem` could resume with a pointer into a freed bucket. The
[SetErr handler](../../../../../libs/acidlibs/errtraplib.c) is installed
in the program task's trap vector. A trap in the input task cannot
use it as the program's recovery path. Protecting individual list updates
would still allow cleanup at the wrong time. Only the program task may
unwind its scopes. At normal exit the client finalizers stop workers
and remove the handler before memlib releases shared storage. Neither
`err1` on the program task nor explicit free-all runs this sequence.
Both can invalidate events still in use during recording or playback.
See [the design](../../design.md#5-protect-shared-state-across-tasks)
for allocator concurrency and [#1462](https://github.com/fubar-coder/bb2-c/issues/1462)
for both failure paths.

## Compiler experiment

[Procedure compilation](../../../../../programs/blitz2/src/tokens2.c)
saves the old flags, clears memlib's `LIBF_USED` on entry and tests it
in `endstate`. Bit 15 of `nstatics` controls the call to `newmem` in
`procfixer`. The same decision emits `freelast`. A dependency introduced
while linking a library can set this flag even when the procedure itself
allocates nothing.

The first use of [strings1lib](../../../../../libs/acidlibs/strings1lib.c)
links its call to `globalloc` for the program's string work buffer.
That call runs at startup. The copy operation and loading the buffer in
a3 need no local block. Two controls isolate the effect.

1. **Prime** uses the unmodified compiler. An uncalled copy of
   `ptext` named `pprime` immediately before it is the first user of
   the work area. No changes were made to the timed expressions.
2. **Global** uses the original [program](btemps.bas). A [private
   compiler build](probe.cmake) treats only the reference from library
   65235 to token $C002 as a program dependency. Other uses in the
   procedure still count. Both `handletoks` in the sizing pass and
   `handlejsrs` in the output pass must agree. Changing only the
   output pass caused the compiler's size check to reject the result
   (4,986 versus 4,972 code bytes). The final probe passes the check.

Both controls remove exactly 2,000 `newmem` and 2,000 `freelast` calls
from each of the two loops below. This leaves zero pairs in `scratch`
and 2,000 in `store` for the enclosing function. The amount allocated,
all Exec counters and the scope counts for the six other loops stay the
same. The following table compares the normal compiler with Global.

| Case and profile | Current | Current + Global | Short | Short + Global | Private | Private + Global |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `scratch`, standard | 3,050.1 | 2,627.4 | 3,681.1 | 2,627.3 | 3,306.5 | 2,625.5 |
| `scratch`, Chip only | 3,050.7 | 2,627.5 | 3,679.5 | 2,625.5 | 3,306.7 | 2,627.5 |
| `store`, standard | 6,793.7 | 6,372.6 | 7,190.9 | 6,137.6 | 6,611.0 | 5,930.4 |
| `store`, Chip only | 6,564.0 | 6,142.7 | 7,207.9 | 6,154.0 | 6,626.2 | 5,946.0 |

This narrow optimization applies only where the global initialization
causes the extra frame. A production compiler should distinguish linking
a dependency from requiring local storage. Preserve frames for local
string assignments, by-value string parameters, local structures,
arrays and any call whose effect on the current list is unknown. A
library number alone cannot guarantee the behaviour of replacement
libraries. Check both source orders, both compiler passes, debug options
and third-party libraries before adopting this outside the experiment.
The allocator change does not depend on a compiler optimization.

### Original compilers and declaration order

[Compiler issue #1461](https://github.com/fubar-coder/bb2-c/issues/1461)
tracks the order dependence. [twins.bas](twins.bas) puts two identical
string functions before any other string use. Compile it again with only
the first two definitions swapped. The order of the calls in the main
program stays the same. The third expression calls `storetext`, which
calls `nexttext` and stores a local string.

| Compiler | First definition | Pairs in firsttext | Pairs in nexttext | Pairs in storetext including nexttext |
| --- | --- | ---: | ---: | ---: |
| 1.95, 2.10, port | firsttext | 1 | 0 | 1 |
| 1.95, 2.10, port | nexttext | 0 | 1 | 2 |
| Global probe | either | 0 | 0 | 1 |

These are counts of `newmem` / `freelast` pairs. In all 16 observations
the three lengths were 11, 11 and 11. The two string functions allocated
no blocks and the control allocated and released one 20-byte payload.
Runtime error checking on and off produced the same counts.

For these separate observations build target `blitz2_ref` for 1.95 and
use the CD's `BLITZ2/BLITZ2` for 2.10. Use the same port deflibs and
[instrumented current memlib](traffic.cmake) in all four builds.
The source reads a counter pointer supplied by this instrumented
library and must only be run with it. Tokenize both sources with
`tedsrc tok` and the regular TED token file. Use the standard A500
pass from the [driver](run.cmake) with both sources, substituting
each compiler in the `clib` configuration and selecting both values
of `runtime_errors` in turn. Read the three lines in call order.
The first four values count scopes entered, blocks allocated, blocks
released and scopes left. The other four count AllocMem, TypeOfMem,
FreeMem and payload bytes.

## Reproduction

Use the [original setup](README.md#reproduction) with the same Ninja
build. The compiler probe links a separate `tedstub-c` from the build's
objects and a modified copy of its core archive. All files it writes
are under the specified output directory. Set `study` to this directory
and `build` to the completed Amiga build.

```sh
out=$(mktemp -d)
for trace in OFF ON; do
  cmake -DBUILD="$build" -DOUT="$out/stock" -DLAYOUT=private -DTRAFFIC="$trace" -P "$study/run.cmake"
  for layout in current short private; do
    for control in PRIME PROBE; do
      cmake -DBUILD="$build" -DOUT="$out/$control-$layout" -DLAYOUT="$layout" \
        -DPROGRAM=btemps -D"$control"=ON -DTRAFFIC="$trace" -P "$study/run.cmake"
    done
  done
done
```

[Cycle data](scope-cycles.tsv) and [call counts](scope-traffic.tsv)
use the previous formats with an extra experiment column. `stock`
selects the unmodified compiler, `prime` the source order control
and `global` the compiler probe. Current and Short with the normal
compiler are in the [original measurements](cycles.tsv). The additional
54 timing sessions and 18 counter sessions cover successful calls.
They do not establish correctness under concurrent execution or
injected allocation failure.
