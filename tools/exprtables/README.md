# exprtables

Readable tables of the type rules of an expression in `blitz2` (OpenSpec
change `expr-tree-5-operand-typing`, design decision 3): for one operation
of two values, keyed by operator, left type, right type and wanted type,
the type each operand is taken in and the result type, with the exceptions
as notes naming their issues; the constants under each wanted type and
beside an operand. `page` writes them as the page
[`docs/blitz2/expression-type-tables.md`](../../docs/blitz2/expression-type-tables.md)
or checks the committed page. The logic is `tools/lib/exprtype_tables`
(`exprtype_tables.h`: the rule set of the type so far in `rules.c`, the rows
of `exprtype.tsv` as decisions in `tsv.c`, the operand typing of rule P+ and
the candidates in `cand.c`, the page and its comparison in `page.c`), which
links `programs/blitz2/src/exprtype.c` and `exprtyping.c`; tested by
`tools/tests/test_exprtables.cpp`.

## Usage

```
Usage: exprtables [OPTIONS] SUBCOMMAND

Readable tables of the type rules of an expression in blitz2, from the decisions
of programs/blitz2/src/exprtype.c.

OPTIONS:
  -h,     --help              Print this help message and exit

SUBCOMMANDS:
  page                        the page of the tables, written or checked
```

```
Usage: exprtables page [OPTIONS]

the page of the tables, written or checked

OPTIONS:
  -h,     --help              Print this help message and exit
  -o,     --out FILE          write the page to FILE (default: stdout)
          --check FILE        compare the committed page FILE with the generated one
          --tsv FILE          take the decisions from the rows of exprtype.tsv FILE, not from
                              exprtype.c

Without --out and --check the page goes to stdout. With --check it is written
only to --out, and only if FILE equals it (a file at --out is removed
otherwise). Exit status 0, 1 the pages differ (one message per differing line,
FILE:LINE: ..., at most ten, and their number), a file cannot be read or
written, or a decision has no row in the --tsv table, 2 usage error.
```

`page` makes the page by the compiler's rule, the operand typing of rule
P+ (#1216): the operations from the expression matrix's model
(`EM_RULES_DECIDED`, `ett_rules_cand`; the typing pass `exprtyping.c`
agrees with it on every cell, `test_exprtyping`), the constants beside an
operand from `exprtyping.c` (`ett_pplus_beside`), and what the pass does
not type (a constant alone, the bit test operators, the Word operations of
a later index, #978) from the decisions of `exprtype.c`. `--tsv` takes
those decisions from the rows of the committed table
`programs/blitz2/tests/host/exprtype.tsv` instead (each decision the page
needs must have its row there). Without `--out` and `--check` the page
goes to stdout; `--out` writes it to a file; `--check` compares the
committed page with it line by line and writes `--out` only if they are
equal.

## Inputs and outputs

The page is Markdown (GitHub tables). `--tsv` reads `exprtype.tsv` (its
format is in its header, written by `test_exprtype`). The messages of a
failed check go to stderr: `FILE:LINE: differs from the generated page:`
with the committed line and the generated one, `FILE:LINE: missing:` (the
committed page ends earlier), `FILE:LINE: not in the generated page:`, at
most ten, then `FILE: lines that differ from the generated page: N`.

## Exit codes

0 success; 1 the pages differ, a file cannot be read or written, a
malformed `--tsv` table, or a decision without its row there; 2 usage
error.

## Callers

* `tools/exprtables/CMakeLists.txt`: the build step of the target
  `expression_type_tables` (in the default build of the host side)
  generates the page into the build directory with `page --check`, so a
  committed page that differs fails the build; the target
  `expression_type_tables_update` writes the committed page after an
  intended change of the rules. The ctests `exprtables_page` (the
  committed page), `exprtables_page_tsv` (the same from `exprtype.tsv`)
  and `exprtables_page_broken` (`page-broken.cmake`: a copy with a changed
  cell and one without a note must fail the check).

## Example

```
$ exprtables page --check page.md
page.md:62: differs from the generated page: | B | B | B B → W | B B → W | W W → W | L L → L | Q Q → Q | F F → F |
  generated: | B | B | B B → W | B B → W | W W → L | L L → L | Q Q → Q | F F → F |
page.md: lines that differ from the generated page: 1
```
