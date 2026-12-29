# Procedure timings with the current memlib and two pool prototypes

The [combined measurements](revised.md) use the marker below the cutoff,
the exact legacy length and 64 global chains. They also compare both
entry families directly with Exec. The [direct allocation study](direct.md)
separates allocation, release, task protection and register costs and
compares smaller builds of the same prototype.

This experiment changes only the memlib member of a private `acidlibs`
and runs compiled Blitz programs. It compares with the current C port
at `b51f00fb3`. The earlier [sized-object study](../classes.md) measured
a different API against raw Exec. Here the compiler, parameter passing,
string copying, list management and register preservation all contribute
to the cycle count.

The [follow-up study](scope.md) measures private local list management
and distinguishes a global string initializer from procedure-local
allocation in a separate compiler build.

These prototypes use the second legacy header word for routing.
The [revised layout](../../design.md#legacy-block-header) keeps the
exact length and adds a marker for payloads through 87 bytes.
This changes `local16` from a 24-byte slot to a 32-byte slot. The
figures below describe the measured prototypes.

- **Current** uses [the port's memlib](../../../../../libs/acidlibs/memlib.c)
  unchanged, including its list header buckets and assembly entry points.
- **Pool** uses the [experimental legacy entry points](legacy.c), a
  16-byte pool header, 384 bytes of slots and the 96-byte cutoff.
  The legacy header occupies eight bytes. Entry and exit protect list
  state with normal Exec `Forbid` and `Permit` calls. Scope exit detaches
  the list and then protects each block release separately.
- **Short** keeps those sizes and protection. Where no bucket needs
  returning, it detaches the list and releases its first block in one
  protected section. It permits task switches between blocks. It also
  inlines reserve handling and recognizes the last object in the only
  available pool of a class and type. The difference between the two
  prototypes includes all these changes.

All three versions retain the same eight-entry list header buckets.
The prototypes share the [C pool core](../pool.c), support the existing
four membase entries and use the pool address tagged in the low bit of
the second 32-bit header field. No caller in this test switches to `AllocObject`
or `FreeObject`. The [future string ownership and arena design](../../../string-memory-management/design.md)
would change the calls being measured. The prototypes omit the new
sized interface, recovery after allocation errors and compatibility work
outside these workloads. They are unsuitable for distribution.

## Cycles per invocation

Median of three cold boots per layout, machine and program. The
standard A500 has Chip and slow RAM. The second profile has Chip RAM
only. A negative change means fewer cycles for Short than Current.
The [full results](cycles.tsv) retain the CIA-B ticks for every run.

| Program and case | Standard current | Pool | Short | Change | Chip current | Pool | Short | Change |
| --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `bproc.pstr` | 7,269.8 | 5,999.1 | 5,609.7 | -22.8% | 8,333.7 | 6,605.7 | 5,834.8 | -30.0% |
| `bproc.fstr` | 7,344.7 | 6,067.6 | 5,682.4 | -22.6% | 8,411.3 | 6,680.9 | 5,908.4 | -29.8% |
| `bproc.pgrow` | 9,957.9 | 9,179.2 | 8,168.7 | -18.0% | 11,595.6 | 9,807.9 | 8,411.0 | -27.5% |
| `brec.rec20` | 5,094.3 | 4,464.0 | 4,130.3 | -18.9% | 5,216.1 | 4,947.2 | 4,449.6 | -14.7% |
| `btemps.local16` | 3,583.5 | 4,238.4 | 3,345.2 | -6.7% | 3,343.2 | 4,246.3 | 3,353.2 | +0.3% |
| `btemps.numbers` | 532.5 | 532.5 | 534.4 | +0.4% | 534.4 | 532.5 | 534.4 | +0.0% |
| `btemps.four` | 12,735.5 | 10,263.0 | 9,083.6 | -28.7% | 12,209.9 | 11,197.8 | 9,441.4 | -22.7% |
| `btemps.scratch` | 3,050.1 | 3,711.4 | 3,681.1 | +20.7% | 3,050.7 | 3,712.0 | 3,679.5 | +20.6% |
| `btemps.store` | 6,793.7 | 8,113.7 | 7,190.9 | +5.8% | 6,564.0 | 8,129.3 | 7,207.9 | +9.8% |
| `btemps.join` | 7,564.2 | 6,287.8 | 5,902.4 | -22.0% | 8,399.2 | 6,901.0 | 6,128.3 | -27.0% |
| `btemps.wide` | 9,747.6 | 8,900.8 | 7,912.9 | -18.8% | 9,977.4 | 9,224.5 | 8,042.6 | -19.4% |
| `btemps.step` | 16,946.8 | 17,002.3 | 15,366.2 | -9.3% | 17,752.5 | 17,638.5 | 15,616.2 | -12.0% |

## What each case measures

[The additional Blitz program](btemps.bas) warms each case once and
then times 2,000 calls. It checks the last return value after each loop.
The separate [traffic runs](traffic.tsv) confirm the following counts
per iteration on both machines. Payload bytes include the string's
eight bytes of metadata and one terminator, before memlib's own header.

| Case | Work in the timed loop | Scope pairs | Blocks | Payload bytes |
| --- | --- | ---: | ---: | ---: |
| `numbers` | Two numeric locals and arithmetic | 0 | 0 | 0 |
| `local16` | Seven-character local string, return length | 1 | 1 | 16 |
| `four` | Four such locals, return sum of lengths | 1 | 4 | 64 |
| `scratch` | Append a string function's result between a prefix and suffix, take length | 1 | 0 | 0 |
| `store` | Evaluate the same expression in a second function and assign to a local | 2 | 1 | 20 |
| `join` | String parameter plus a local copy with one character appended | 1 | 2 | 61 |
| `wide` | String parameter plus a local made from two copies and a separator | 1 | 2 | 82 |
| `step` | String parameter plus a local growing from 1 to 22 to 43 characters | 1 | 4 | 123 |

The compiler uses [procedure prologue and exit calls](../../../../../programs/blitz2/src/tokens2.c)
when the body uses memlib. A plain numeric frame in this program
does not call it. The `scratch` function returns `"["+String$("x",n)+"]"`
into the caller's work area. Both libraries observe 2,000 opens and
closes of empty lists and zero block allocations. Only the prototypes
add task protection to each of those two list operations. An isolated
[Forbid/Permit pair](../README.md#isolated-operations) was about 256
cycles. Two such pairs explain much of the regression. The remaining
difference includes C entry code and register saves. `store` incurs a
second scope for its caller. The comparison with `scratch` also includes
the extra function call and assignment.

For `local16` the 16-byte request plus the legacy header uses a
24-byte slot. The last occupied slot goes back to the reserve on every
return. The next invocation reattaches the empty pool. With `four`
the same transitions cover four allocations. The global string argument
is initialized only after these loops.

[The existing procedure benchmark](../../../../../tests/perf/bench/bproc.bas)
copies a 21-character parameter into a local in `pstr` and `fstr`.
The latter returns the length. The 30-byte payload plus eight bytes
fits a 48-byte slot. The global argument already occupies a slot of
this class. Neither return empties its pool. `pgrow` first assigns a
one-character local, then replaces it with the copied parameter.
[The recursion benchmark](../../../../../tests/perf/bench/brec.bas)
performs 100 descents of 21 calls each. The timing table divides the
net cost of a descent by 21.

## Exec calls and limits

Counts include the list header buckets. The two prototypes have
identical counts. Each row covers the entire loop on either profile
unless stated otherwise.

| Case | Current AllocMem / FreeMem | Prototypes AllocMem / FreeMem | Prototypes TypeOfMem |
| --- | ---: | ---: | ---: |
| `local16` | 2,000 / 2,000 | 0 / 0 | 0 |
| `four` | 8,000 / 8,000 | 0 / 0 | 0 |
| `pstr`, `fstr` (each) | 4,000 / 4,000 | 0 / 0 | 0 |
| `pgrow` | 6,000 / 6,000 | 1 / 0 | 1 |
| `rec20`, standard | 2,201 / 2,200 | 103 / 100 | 2 |
| `rec20`, Chip only | 2,201 / 2,200 | 202 / 200 | 101 |

At maximum recursion depth, 21 parameter copies and the global
argument need three pools of eight 48-byte slots. The global keeps
one pool live. The standard machine can keep the other two in the
non-Chip reserve between descents. The Chip reserve can keep only one.
The extra 99 allocations and 100 frees on Chip follow from that limit.

Both prototypes pass the [standard procedure and recursion budgets](../../../../../tests/perf/budgets.txt)
in all three runs. For the [Chip-only check](../../design.md#acceptance-limits)
the first two Current runs used 3,343.182 and 3,343.292 cycles per
`local16` call. The limit is `ceil(1.01 * 3343.292) + 3 = 3380`.
Pool misses it at 4,246 cycles. Short uses 3,353 cycles in all three
runs and meets the zero-traffic requirement. Even with the same
Exec call counts, the cost of returning the last slot matters.
The largest spread over three boots in any cell was 4.3 cycles.

The linked memlib hunks measured 920 bytes for Current, 2,216 for
Pool and 2,496 for Short with `m68k-amigaos-size`. This includes the
static state. The heap cost of up to two spare non-Chip pools and
one spare Chip pool adds 400 bytes each. The runs measure repeated
calls. They do not measure peak heap usage, fragmentation or task
latency. The full implementation will need a fresh measurement.

## Reproduction

Use a completed Amiga build with the performance fixtures, host tools,
cross compiler and [emulator setup](../../../../../tests/README.md).
From the repository root, set `AMIGA_EMULATION_DIR` as for the perf
tests and run the [driver](run.cmake) with a fresh output directory.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench/procedures
out=$(mktemp -d)
cmake -DBUILD="$PWD/build/amiga-review" -DOUT="$out" -P "$study/run.cmake"
cmake -DBUILD="$PWD/build/amiga-review" -DOUT="$out" -DTRAFFIC=ON -P "$study/run.cmake"
```

Select a subset with e.g. `-DLAYOUT=short -DPROFILE=chip -DPROGRAM=btemps -DRUNS=1`.
The [private build](build.cmake) verifies the original library order
by rebuilding the bundle and comparing it byte for byte with the
installed build output. The driver uses the cycle-exact A500
`perf_bproc.pass` configuration, disables snapshots and sets
`bogomem_size=0` for Chip only. Each program runs in a new emulator
session. The timing runs use the regular compiler and string libraries,
with runtime checks off. Each CIA-B timer tick represents ten CPU cycles.
Subtract the empty loop before dividing by calls per iteration.

```text
cycles per call = (10 * ticks / iterations - 10 * control_ticks / 20000)
                  / calls_per_iteration
```

Take the median of the three results for each case. The driver prints
`results perf` output and saves the observations under each run's
`obs/` directory. The distinct counter builds use a
[copy of the current assembly](traffic.cmake) or `TRAFFIC` in the
prototype. The [instrumented programs](sources.cmake) get a pointer
to the counters via an extra global string at setup. Subtracting the
snapshots around each loop excludes this setup and the warmup calls.
The eight values following the loop index in each `trace` line have
the same order as the last eight columns of [traffic.tsv](traffic.tsv).
No cycle figures come from those 18 counter sessions.
