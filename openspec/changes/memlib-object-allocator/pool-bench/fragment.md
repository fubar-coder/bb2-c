# Fragmentation in three CD examples

[Variant A](variant-a.md) kept the Exec free list short when many
retained strings grew or were freed out of order. It also tied up space
in partly occupied pools. In the clean-start comparisons below raw Exec
always left a larger contiguous allocation available. The comparison
with current memlib depends heavily on whether empty strings share
storage.

The [replay](fragment.h) runs the allocation patterns of selected
string variables on emulated Kickstart 1.3. The programs themselves
were inspected with `bbsrc detok`. These are selected examples from
the [CD source list](../../../../tests/data/blitz2-cd.tsv), with no
estimate of their frequency in real applications.

## What was measured

All five cases use the same executable and call Exec with MEMF_PUBLIC.
On growth they release the old allocation before obtaining the new one.
Shorter assignments retain the capacity as in
[strings2lib](../../../../libs/acidlibs/strings2lib.c). Lengths exclude
the terminator. Each private string requests capacity plus nine bytes.

| Case in the [data](fragment.tsv) | Allocation per string | First empty assignment |
| --- | --- | --- |
| `exec` | Raw Exec | Shared |
| `shared8` | Exec with eight extra memlib bytes | Shared |
| `old` | Exec with eight extra memlib bytes | Private |
| `fixed` | A with a private trailing byte and 400-byte pools | Shared |
| `fixed-private` | Same pools as A, including for empty strings | Private |

The individual cases model allocation sizes. They omit the global
list bucket and its bookkeeping. The shared object is static.
Comparing `old` with `shared8` isolates the planned empty-string change.
Compare `old` with `fixed-private` to hold private empty strings constant,
or `shared8` with `fixed` to hold shared empty strings constant.
The tables call the two pooled cases A private and A respectively.
They exclude the prototype's 140 bytes of fixed allocator state and
any change in linked code size.

With one initial free extent in the selected memory type, count free
extents in Exec, sum all free bytes outside the largest extent and
measure how much smaller that largest extent has become since start.
Here this last amount equals **bytes held plus free bytes outside the
largest extent**. Smaller is better for a subsequent large allocation.
All numbers below are identical on the two A500 profiles.

| Workload | Variant | Held, bytes | Free extents | Free outside largest, bytes | Loss of largest, bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| Scores after 100 updates | Exec | 160 | 1 | 0 | 160 |
| | Old | 240 | 1 | 0 | 240 |
| | A | 400 | 1 | 0 | 400 |
| Sheet after eight inserted columns | Exec | 4,528 | 11 | 96 | 4,624 |
| | Old | 8,176 | 20 | 304 | 8,480 |
| | A private | 8,000 | 1 | 0 | 8,000 |
| | Shared8 | 6,160 | 11 | 176 | 6,336 |
| | A | 6,400 | 1 | 0 | 6,400 |
| Sheet after editing 48 values | Exec | 2,664 | 25 | 192 | 2,856 |
| | Old | 6,184 | 25 | 384 | 6,568 |
| | A private | 6,000 | 1 | 0 | 6,000 |
| | Shared8 | 3,592 | 25 | 384 | 3,976 |
| | A | 4,400 | 1 | 0 | 4,400 |
| Viewer after loading | Exec | 46,504 | 1 | 0 | 46,504 |
| | Old | 55,768 | 1 | 0 | 55,768 |
| | A private | 57,600 | 1 | 0 | 57,600 |
| | Shared8 | 51,880 | 1 | 0 | 51,880 |
| | A | 55,200 | 1 | 0 | 55,200 |

For the 48 edits, A preserves 2,168 more contiguous bytes than the
old layout. Sharing the 108 initially empty cells already saves 2,592
bytes on the individual path. Pooling then costs 424 contiguous bytes
relative to that path. The 24 small holes under raw Exec cost just
192 bytes in total. A eliminates them but needs 1,736 more backing
bytes, leaving 1,544 fewer contiguous bytes.

## What pooling saves with private empty strings

On loading the sheet, the old layout holds 5,800 bytes and A private
holds 4,800. The 108 private empty strings each cost 24 bytes under
the old layout. With A each needs a 12-byte slot, including nine
client bytes and the marker. The 12-byte class grows from 21 to 129
objects, or from one pool to five. Those extra four pools cost 1,600
bytes. Subtracting the old layout's 2,592 bytes for empty strings
from both sides would overstate the benefit of sharing them in A.

With private empty strings, A still saves 176 bytes after the column
insertions and 184 after the edits. With shared empty strings, A costs
240 and 808 bytes more respectively than individual memlib blocks.
The sheet happens to pack many tiny objects into the smallest class.
In the viewer example A private costs 1,832 bytes more than Old.

The [118-document sizing model](../sizing.cmake) gives a wider comparison.
These are sums of per-document backing bytes on loading, with an
eight-byte direct header. Calculate each document separately using
the [same inputs](../sizing-files.txt) and empty pools at the start.

| First empty assignment | Individual with memlib header | A | Change | Documents where A uses less / more |
| --- | ---: | ---: | ---: | ---: |
| Private | 1,328,512 | 1,389,416 | +4.58% | 25 / 93 |
| Shared | 1,090,912 | 1,250,616 | +14.64% | 0 / 118 |

Sharing empty strings reduces both totals. It saves 237,600 bytes on
the individual path and 138,800 with A. Run the model with
`-DEXTRA_BYTES=1` and add `-DSHARED_EMPTY=ON` for the second row.

## Which operations come from the programs?

- **DEFENDER** (`BLITZ2_PDDISK_1/DEFENDER/DEFENDER.BB2`, lines 85–111
  and 1079–1107). Ten names start at three characters each. Input
  limits a replacement name to three characters. Model 100 new first
  places, shifting all nine other names each time. The ten destinations
  need no new allocation after initialization. This says nothing about
  the game's other strings or graphics.
- **BSPREAD** (`EXAMPLES/MARKSDEMOS/BSPREAD/BSPREAD.BB2`, lines
  193–206, 246–258, 308–346 and 394–421). Read the accompanying
  `EXAMPLES/EXAMPLE.SHEET` in column order. It has 14 columns by 16
  rows, including 116 nonempty text buffers. Repeatedly insert a column
  before the first one, moving cells from right to left. Only a source
  with a nonzero result flag assigns text. Clearing the flag leaves
  the destination buffer in place. The example's relative column
  references remain one letter wide over eight insertions. In a separate
  run start again from the input and replace the 48 short numeric
  constants with eight-digit values in file order. Both user action
  sequences were chosen for the experiment.
- **TEXTVIEW** (`EXAMPLES/AMIGAMODE/TEXTVIEW.BB2`, lines 11 and
  18–30). Load `BUM9B/BUM9DOCS/DOCS_OTHERLIBS/NEILSREQTOOLSLIB.DOC`.
  Its 834 lines include 162 blanks, no gadget directives and no line
  longer than 80 bytes. The viewer keeps the lines until exit. There
  is no scattered release in that code path.

## A separate stress case

After loading the viewer data, release half of the 672 nonempty lines
in steps of 73 modulo 672 and then allocate the same lengths again in
that order. This extends the earlier [timing workload](variant-a.md)
and goes beyond the viewer's behavior.

| Phase | Variant | Held, bytes | Free extents | Free outside largest, bytes | Loss of largest, bytes |
| --- | --- | ---: | ---: | ---: | ---: |
| Half released | Exec | 23,360 | 314 | 23,144 | 46,504 |
| | A | 55,200 | 1 | 0 | 55,200 |
| Refilled | Exec | 46,504 | 63 | 744 | 47,248 |
| | A | 55,200 | 1 | 0 | 55,200 |

All 336 releases leave the backing pools in place. The next 336
requests can use their slots. Exec instead makes the free ranges
available to any suitable allocation. After the refill, 744 bytes
remain in holes under Exec. A has a stable footprint throughout.

## Starting with the OS free list

The first pass uses the actual post-startup free list. In the standard
profile there are 14 free extents in non-Chip public memory before the
test, with 4,384 bytes outside the largest extent. After loading and
editing the sheet, the count goes from 9 to 33 with raw Exec and from
14 to 14 with A. The largest extent stays at 848,816 bytes with raw
Exec and falls to 846,816 with A. Small requests can fill existing
holes too narrow for a pool. On Chip only there are initially 13
extents with 8,776 bytes outside the largest. The same edits leave
the largest extent unchanged in both cases.

The second pass temporarily fills the small extents with eight-byte
allocations. It verifies that a single extent remains, then repeats
the workloads and returns the temporary storage. The replay checks
the sum of each MemHeader's free chunks against its free count.
Each case restores the initial free bytes, largest extent, extent
count and bytes in extents smaller than 400. Checks are per memory
type. The standard A500 allocates from the region Exec labels Fast
(slow RAM in this profile), leaving Chip RAM unchanged. The other
profile uses Chip RAM alone.

## Reproduction and limits

Use the [same A500 setup](README.md#reproduction) and a fresh output
directory. The [fixture reader](fragment.cmake) checks both CD inputs
and extracts only lengths and result flags.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
runner="$PWD/build/amiga/host/tools/amiga_run/amiga_run"
cmake -DFRAGMENT=ON -DOUT=/tmp/pool-fragment -DRUNNER="$runner" -P "$study/run.cmake"
```

Add `-DCD=/path/to/ultimate-blitz-basic-2.1` before `-P` as needed.
The [snapshots](fragment.tsv) were identical across three independent
boots per profile. Rows give the selected memory type. Allocation and
release counts describe private client buffers, including replacements.
The `boot` and `single` passes measure the two starting conditions.
The replay excludes GUI and file buffers, temporary strings, expression
evaluation, other clients, competing tasks and allocator code size.
All private strings fit the pool cutoff. Interleaving other allocations
or releasing entire nonadjacent pools can also fragment Exec memory.
These measurements establish what happens to the free list in the
selected cases. They cannot establish a typical reduction for all
CD programs or the probability of running out of contiguous memory.
