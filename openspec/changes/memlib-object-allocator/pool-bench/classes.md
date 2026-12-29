# Adding an 80-byte class or changing the cutoff

With 384 bytes of slots per pool, **keep the 96-byte class**. A separate
80-byte class would cost just as much for each group of four objects.
It can also create a second partly filled pool. Replacing the 96-byte
class with 80 shifts many common string lengths to the direct list.

## Where the bytes go

Every pool has a 16-byte header. With one class per pool, four 80-byte
slots leave 64 bytes out of 384 unused. A fifth slot would need 400
bytes of slots, making the Exec allocation 416 bytes. Four 96-byte
slots use all 384 bytes.

In the [118 documents](../sizing-files.txt) the current design uses
1,654 pools of 96-byte slots. Splitting the class makes that 698 pools
of 80 and 1,001 pools of 96. For any one file the sum of the two counts
rounded up to groups of four can only stay the same or grow by one.
It stays the same in 73 files and grows in 45. That costs **18,000
extra bytes** across all files.

| Component | 96 only | 80 and 96 | Change |
| --- | ---: | ---: | ---: |
| Padding in occupied slots after the marker, all classes | 151,914 | 109,994 | −41,920 |
| Unusable bytes after the last complete slot | 0 | 44,672 | +44,672 |
| Complete unused slots | 124,636 | 139,164 | +14,528 |
| Pool headers | 46,736 | 47,456 | +720 |

A mixed pool could in principle use its 64-byte tail for a request from
the 64-byte class. Suppose all such requests could be assigned to these
tails first, regardless of arrival order, with no tracking cost. In
each file subtract up to one 64-byte request per 80-byte pool, then
round the remaining demand up to groups of six. Even this idealized
packing saves only 109 regular pools, or 43,600 bytes. Charging 320
bytes of slots for each 80-byte pool saves 44,672 bytes and keeps one
class per pool. Only the latter policy was implemented for timing.

## Which strings move to Exec?

For [Variant A](variant-a.md), a string requests its capacity plus
nine bytes. The allocator reserves one more byte for the pool offset
or direct marker. With the shared empty string, 16,086 requests remain.
Of these, 6,456 currently use the 96-byte class.

| String capacity | Caller bytes | Requests | Slot at an 80 cutoff | Slot at an 88 cutoff |
| --- | --- | ---: | --- | --- |
| 55–70 | 64–79 | 2,620 | 80 | 88 |
| 71–78 | 80–87 | 3,572 | Direct | 88 |
| 79–86 | 88–95 | 264 | Direct | Direct |
| 87 and up | 96 and up | 414 | Direct | Direct |

At a cutoff of 80, 3,836 additional objects in 103 files go to Exec.
The longest direct list grows from 28 to 314 entries. Dropping the
96-byte class without a replacement sets the cutoff to 64 and raises
the direct count to 6,870, with up to 428 in one file. These figures
apply to sized string objects. Legacy requests instead add their
eight-byte block header and omit the marker.

## Storage at the end of each load

The [memory model](classes.cmake) and the Amiga runs use the same
[layouts](class-list.cmake). Each file starts empty. The total sums
the live backing allocations across files. The peak is the highest
individual file. The call count includes pools and direct blocks.
Static allocator state is 140 bytes with seven classes. An eighth
class adds 16 bytes for four list heads, and removing a class saves 16.
The table excludes static state, code and list buckets.

`add` retains 96, `cut` sets a new maximum. The area column is the
space for slots in the new class. All other classes keep 384 bytes.
A suffix of `dbl` selects a doubly linked direct list with a 16-byte
header. All other pooled cases use a singly linked list with an
eight-byte direct header. Every pool header is 16 bytes.

| Layout | Area | Total bytes | Change | Peak | Direct | Exec calls |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | – | 962,224 | – | 46,504 | 16,086 | 16,086 |
| Individual +8 | – | 1,090,912 | – | 51,880 | 16,086 | 16,086 |
| `fixed` | 384 | 1,250,616 | – | 55,200 | 414 | 3,335 |
| `add80` | 384 | 1,268,616 | +1.44% | 55,600 | 414 | 3,380 |
| `cut80` | 384 | 1,238,584 | −0.96% | 54,160 | 4,250 | 6,215 |
| `add80x4` | 320 | 1,223,944 | −2.13% | 53,744 | 414 | 3,380 |
| `cut80x4` | 320 | 1,193,912 | −4.53% | 52,304 | 4,250 | 6,215 |
| `add80x5` | 400 | 1,226,952 | −1.89% | 53,568 | 414 | 3,253 |
| `cut80x5` | 400 | 1,196,920 | −4.29% | 52,128 | 4,250 | 6,088 |
| `cut80dbl` | 320 | 1,227,912 | −1.82% | 54,816 | 4,250 | 6,215 |
| `cut64` | 384 | 1,183,232 | −5.39% | 52,296 | 6,870 | 8,137 |
| `cut64dbl` | 384 | 1,238,192 | −0.99% | 55,720 | 6,870 | 8,137 |
| `add76` | 384 | 1,241,016 | −0.77% | 54,400 | 414 | 3,311 |
| `cut84x4` | 336 | 1,186,936 | −5.09% | 51,584 | 2,026 | 4,546 |
| `add88x4` | 352 | 1,209,400 | −3.30% | 52,176 | 414 | 3,359 |
| `cut88x4` | 352 | 1,200,856 | −3.98% | 51,984 | 678 | 3,533 |
| `cut88` | 384 | 1,251,672 | +0.08% | 55,408 | 678 | 3,533 |

The 76- and 84-byte slots preserve four-byte alignment. Like the
12-byte slots, they alternate between two positions modulo eight.
With private empty strings the 9,900 extra requests add 138,800 bytes
to every pooled layout. The differences in bytes between pooled
layouts stay the same.

## Cycles per allocation and release

[All timings](classes.tsv) use the [same procedure](geometry.md#cycles-and-partially-empty-pools)
as the pool size study. The standard A500 has Chip and slow RAM. The
second A500 has Chip RAM only. For each of three cold boots per profile,
sum net CIA-B ticks over all files, multiply by ten and divide by 16,086.
Report the median. Compare with the control in this run because the boot
layout affects the Exec free list. The `fixed` corpus binary is identical
to the one from the preceding study. The widest spread in any of
these corpus results was under 1.3 cycles per pair across boots.

| Layout | Reverse | Forward | Mixed | Chip reverse | Chip forward | Chip mixed |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 2,699 | 2,834 | 3,833 | 2,665 | 2,795 | 3,801 |
| `fixed` | 2,254 | 2,269 | 2,278 | 2,299 | 2,315 | 2,324 |
| `add80` | 2,281 | 2,298 | 2,305 | 2,324 | 2,342 | 2,350 |
| `cut80` | 2,660 | 3,220 | 3,053 | 2,681 | 3,243 | 3,080 |
| `add80x4` | 2,324 | 2,344 | 2,350 | 2,358 | 2,373 | 2,381 |
| `cut80x4` | 2,690 | 3,248 | 3,081 | 2,729 | 3,279 | 3,121 |
| `add80x5` | 2,282 | 2,299 | 2,305 | 2,318 | 2,335 | 2,341 |
| `cut80x5` | 2,656 | 3,207 | 3,038 | 2,658 | 3,215 | 3,049 |
| `cut80dbl` | 2,727 | 2,739 | 2,844 | 2,767 | 2,772 | 2,887 |
| `cut64` | 2,889 | 4,171 | 3,765 | 2,925 | 4,196 | 3,805 |
| `cut64dbl` | 2,952 | 2,976 | 3,193 | 2,970 | 2,990 | 3,217 |
| `add76` | 2,257 | 2,274 | 2,280 | 2,301 | 2,317 | 2,324 |
| `cut84x4` | 2,469 | 2,607 | 2,578 | 2,478 | 2,622 | 2,592 |
| `add88x4` | 2,324 | 2,340 | 2,349 | 2,355 | 2,369 | 2,379 |
| `cut88x4` | 2,341 | 2,372 | 2,376 | 2,374 | 2,402 | 2,408 |
| `cut88` | 2,296 | 2,327 | 2,331 | 2,326 | 2,362 | 2,364 |

Removing the 96-byte class increases the work of both allocating
individual Exec blocks and tracking them until cleanup. The direct
list pushes new entries at the head. Reverse release always finds
the first entry. Releasing in allocation order walks to the tail.
With 320 bytes of 80-byte slots, changing to a doubly linked list
saves 509 cycles per pair in forward order and 237 in mixed order
on the standard A500. Reverse release costs 36 more cycles. The extra
eight bytes per direct block cost 34,000 bytes across the documents.

Keeping the 96-byte class and fitting five 80-byte slots costs only
27 extra cycles per pair in mixed order. It saves 23,664 bytes across
the corpus. Storage falls in 53 files and rises in 52, with 13 ties.
A memory saving in the aggregate does not imply a saving for each
program.

### The cost at the boundary

Each batch holds 192 equal requests before releasing them in mixed
order. The columns give cycles per pair on the standard A500, with
sizes measured in caller bytes. The last two columns instead alternate
63, 79, 81 and 95 bytes, holding just one object at a time. These use
24 measured rounds after two warmup rounds.

| Layout | 79 | 80 | 87 | 88 | Alternating | Alternating Chip |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Raw Exec | 4,041 | 4,045 | 4,040 | 4,038 | 2,330 | 2,340 |
| `fixed` | 2,580 | 2,581 | 2,582 | 2,580 | 2,195 | 2,146 |
| `add80x5` | 2,405 | 2,717 | 2,719 | 2,718 | 2,678 | 3,544 |
| `cut80x4` | 2,678 | 7,364 | 7,360 | 7,512 | 3,030 | 3,848 |
| `cut80dbl` | 2,675 | 5,445 | 5,444 | 5,247 | 3,056 | 3,879 |
| `add88x4` | 2,715 | 2,717 | 2,715 | 2,719 | 2,668 | 4,373 |
| `cut88x4` | 2,718 | 2,721 | 2,720 | 7,514 | 2,712 | 4,424 |

The 88 cutoff benefits from the small number of requests above that
boundary in these documents. A program retaining many strings of
capacity 79 to 86 would hit the direct list instead. Alternating types
also exposes the cost of incompatible spares, especially on the
Chip-only profile.

## Fragmentation

In the [TEXTVIEW replay](fragment.md), load 672 nonempty lines and
then free half in mixed order, starting at index zero and advancing
by 73 modulo 672. The release phase is a synthetic extension. The
original viewer retains the lines until exit. Starting from a single
free extent on the standard A500, each extra free extent counts as
one hole. Loss of contiguous space equals bytes still held plus
free bytes in holes.

| Layout | Held | Holes | Free in holes | Loss of largest block |
| --- | ---: | ---: | ---: | ---: |
| Raw Exec | 23,360 | 313 | 23,144 | 46,504 |
| Individual +8 | 26,048 | 313 | 25,832 | 51,880 |
| `fixed` | 55,200 | 0 | 0 | 55,200 |
| `add80x4` | 53,344 | 1 | 400 | 53,744 |
| `cut80x4` | 37,808 | 123 | 14,400 | 52,208 |
| `add80x5` | 53,568 | 0 | 0 | 53,568 |
| `cut80x5` | 37,632 | 119 | 14,400 | 52,032 |
| `cut64` | 32,664 | 176 | 19,536 | 52,200 |
| `cut84x4` | 44,192 | 64 | 7,296 | 51,488 |
| `add88x4` | 52,176 | 0 | 0 | 52,176 |
| `cut88x4` | 51,984 | 0 | 0 | 51,984 |

Moving from `add80x4` to `cut80x4` gives Exec 15,536 more free bytes
at this point, but only 1,536 more contiguous bytes. Refilling the
same requests consumes all holes in both cases on this profile. With
only Chip RAM the single spare changes the result. Three holes remain
after refilling `cut80x4`. The [full snapshots](classes-fragment.tsv)
also include the boot layout, private empty strings, the spreadsheet
and synthetic group releases.

## Recommendation

Keep the uniform 384-byte area and the 96-byte cutoff for the initial
implementation. Splitting four-slot pools into more classes of the
same capacity cannot reduce storage in this replay. The 76-byte class
fits five slots, but saves only 0.77% and requires a further set of
list heads.

If a second pool size is acceptable, `add88x4` is worth considering.
A 352-byte slot area costs 368 bytes including its header. Retaining
the 96-byte class keeps the direct cutoff unchanged. The replay saves
3.30% of total live storage and 3,024 bytes at the peak for 3.1% more
cycles in mixed order on the standard A500. Going one step further and
dropping 96 would save another 8,544 bytes across all files and only
192 bytes at the peak, while exposing strings of capacity 79 to 86
to the direct-list costs above.

## How to reproduce the experiment

Use the [runner](run.cmake) and the [pinned CD inputs](../sizing-files.txt).
Set `cdroot` to the extracted CD and `runner` to an absolute path to
`amiga_run`. Choose fresh output directories.

```sh
study=openspec/changes/memlib-object-allocator/pool-bench
cmake -DCD="$cdroot" -P "$study/classes.cmake"
cmake -DCD="$cdroot" -DSHARED_EMPTY=OFF -P "$study/classes.cmake"
cmake -DCLASS_TEST=ON -DOUT=/tmp/pool-class-host -P "$study/run.cmake"
for kind in COMPARE CORPUS FRAGMENT
do
    cmake -DCLASS_TEST=ON "-D$kind=ON" -DOUT="/tmp/pool-class-$kind" \
        -DCD="$cdroot" -DRUNNER="$runner" -P "$study/run.cmake"
done
```

The [host guard test](geometry-test.c) ran 78,982 slot round trips
with ASan and UBSan, with leak detection disabled. Both memory types,
all slot positions and all possible nonempty payloads up to the
marker were covered. It checks untouched tails and guards. An
independent host calculation matched the live, halfway and retained
storage for all measured cases. The fragmentation snapshots repeated
exactly on each of three boots per machine.

These are modeled string allocations on emulated Kickstart 1.3. The
[scope and measurement limits](geometry.md#reproduction-and-limits)
of the previous study also apply here. In particular these timings
exclude legacy wrapper list walks, string operations and concurrent
callers. For cases with two pool sizes, only a spare of the requested
size may change class. The cap remains two non-Chip spares and one
Chip spare.
