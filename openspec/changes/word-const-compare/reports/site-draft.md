# Site draft for #1298 (task 4.2)

For the coordinator; nothing here is in `site/`. After writing the files run
`ctest --preset site`. #1302 gets no fix-overview row (decided; the `Case`
is no original bug, it was a regression of #1238's fix in the port:
`openspec/changes/word-const-compare/reports/measurement.md`).

Facts to rely on: `docs/blitz2/expression-types.md`, "A whole constant
compared with a Word variable"; `docs/blitz2/deviations.md`, row #1298.

## 1. `site/data/fixoverview.yaml`

Severity 5 and topic "Compiler" as #978's row (`site/data/fixoverview.yaml:8042`).
Place the row after #978's row (the file is not sorted by issue):

```yaml
  - issue: 1298
    severity: 5
    topic: "Compiler"
    library: "Compiler"
    command: ""
    text: "A Word variable compared with `=` or `<>` with a constant from 32768 to 65535, also a calculation of constants such as `$8000+$1000` or a whole number written with a point such as `36864.0`, matches when it holds that word; the original comparison never matched. A whole number written with a point beside a Byte, Word or Long value is compared as that whole number, not as a Float: `l=100000.0`."
    short: "A Word variable compared with a constant from 32768 to 65535 matches when it holds that word."
    page: expressions
    anchor: word-compare
```

The anchor `word-compare` is the heading id of section 2 below.

## 2. `site/src/content/docs/docs/compared-with-original/expressions/index.md`

A new section directly after "A byte compared with 128 to 255"
(`{#byte-compare}`, line 149 to 174), before "A comparison with a Quick, or
of large Longs":

````markdown
### A word compared with 32768 to 65535 {#word-compare}

A word variable holds -32768 to 32767. Assigning `$9000` (36864) stores the
word $9000, which reads back as -28672. The original then compared the
variable with the number 36864 itself, so the comparison never matched, as
for a byte.

**What happened**

```blitzbasic
w.w=$9000
If w=$9000 Then NPrint "equal" Else NPrint "not equal"
End
```

The original prints `not equal`. Only `If w=-28672` matched.

**With the port**

In `=` and `<>` with a word, a constant from 32768 to 65535 stands for the
word it gives, as in the assignment. This holds for a number, a named
constant, a calculation of constants (`If w=$8000+$1000`) and a whole number
written with a point (`If w=36864.0`) alike. The program prints `equal`, and
`If w=-28672` still matches. The order comparisons stay as they were:
`w<40000` is true for every word.

A whole number written with a point is also the whole number it stands for
in every comparison with a Byte, Word or Long value, as in `l=100000.0` or
`w<40000.0`. The original compared it as a Float, which holds only about
seven digits: `l=100000001.0` matched `l.l=100000000`. A calculation on the
other side, as in `w+1<40000.0`, is still compared as a Float.

Issue: [A word variable compared with a constant from 32768 to 65535 never matches (#1298)](https://github.com/fubar-coder/bb2-c/issues/1298).
````

Check before writing: the title of #1298 on GitHub (the link text above is
a proposal).

## 3. Changes to existing text

### 3.1 `type-system.md`, "`Select` and `Case`" (`{#select}`, line 401 to 427)

The first paragraph says the port compares each `Case` exactly. It stays
true except for a whole `Case` that is the byte or word the `Select` value
holds (#1302). Replace the sentence "`Select` computes ... as `If` does. The
original converted each `Case` ... a `Case 3.5`:" by the same text unchanged
and add after the second example (before "## Bit operators with a
fraction"):

````markdown
A whole `Case` that is a byte or word pattern is the exception, as in the
original. Under a Byte `Select` a `Case` from 128 to 255 and under a Word
`Select` a `Case` from 32768 to 65535 stands for the byte or word it gives,
so these match as in the original:

```blitzbasic
a.b=$90 : w.w=$9000
Select a
  Case $90 : NPrint "byte"
End Select
Select w
  Case $9000 : NPrint "word"
End Select
; original and port: byte, word
```

A number, a named constant, a calculation of constants and a whole number
written with a point all count. Every other `Case` is compared exactly, as
the original does: `Case $FF90` or `Case 144.5` does not match the byte
$90, `Case 36864.5` and `Case 65536` do not match the word $9000.
````

(The first paragraph's "exactly, as `If` does" can stay: the exception is
named right below it.)

### 3.2 `index.md` summary table row of #1238 (line 542)

The row says "Each `Case` is compared exactly, as `If` does: `Case 3.5` does
not match 3". Append before the link: "A whole `Case` that is the byte or word
the `Select` value holds (`Case $90` for a Byte, `Case $9000` for a Word)
matches, as in the original." The row's issue column stays #1238. Do not
change `fixoverview.yaml` row #1238 beyond the same sentence in `text`
(line 9301: add the same sentence; severity 1 stays).

### 3.3 `index.md`, "A byte compared with 128 to 255" (line 149 to 174)

Add to its last paragraph of "With the port": "The same holds for a word
and a constant from 32768 to 65535 ([A word compared with 32768 to
65535](#word-compare))." No other change; its text on `Case` is not there.

### 3.4 Nothing to change

`type-system.md` "Comparisons" (the sections with `100000001>l3` and
`q*2>2.4`) does not mention a literal with a point beside a Word or Long
value; no stale text found. Grep of `site/src/content` for `$90`,
`Case 255`, `36864`, `Select`, `1238`, `978` found only the places above
(and `readable-source.mdx`, `tokens.md`, `datelib.md`, `editor/index.md`,
which are about other things).
