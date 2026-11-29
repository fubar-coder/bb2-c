# exprtables

Readable tables of the type rules of an expression in `blitz2` by the
rules of the OpenSpec change `type-system-rework`: for one operation of two
values, keyed by operator, left type, right type and destination, the
class of the operation and the exception that gives it; the class of a
constant beside an operand. `page` writes them as the page
[`docs/blitz2/expression-type-tables.md`](../../docs/blitz2/expression-type-tables.md)
or checks the committed page. The logic is `tools/lib/exprtype_tables`
(`exprtype_tables.h`: the classes and the page in `tsr.c`, the comparison
of a page in `page.c`; beside them the tables of the flow of the type so far
through `programs/blitz2/src/exprtype.c`, which `blitz2` still takes for the
errors of an expression: its rule set in `rules.c`, the rows of
`exprtype.tsv` as decisions in `tsv.c`, its page in `page.c`), which links
the expression matrix's model (`tools/lib/exprmatrix`) and
`programs/blitz2/src/exprtype.c` and `exprtyping.c`; tested by
`tools/tests/test_exprtables.cpp`.

## Usage

```
Usage: exprtables [OPTIONS] SUBCOMMAND

Readable tables of the type rules of an expression in blitz2, from the rules of
type-system-rework (the expression matrix's model).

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

Without --out and --check the page goes to stdout. With --check it is written
only to --out, and only if FILE equals it (a file at --out is removed
otherwise). Exit status 0, 1 the pages differ (one message per differing line,
FILE:LINE: ..., at most ten, and their number), a file cannot be read or
written, 2 usage error.
```

`page` makes the page by the rules of `type-system-rework`
(`ett_page_tsr`): the class of every operation and of the constants from
the expression matrix's model (`EM_RULES_TSR`, the classes of its nodes),
those of the bit test operators, which the model does not have, from the
compiler's classes (`exprtyping_classify`; `test_exprtables` checks that
the compiler's classes are the model's on every cell of the page). Without
`--out` and `--check` the page goes to stdout; `--out` writes it to a file; `--check` compares the
committed page with it line by line and writes `--out` only if they are
equal.

## Inputs and outputs

The page is Markdown (GitHub tables). The messages of a failed check go to stderr: `FILE:LINE: differs from the generated page:`
with the committed line and the generated one, `FILE:LINE: missing:` (the
committed page ends earlier), `FILE:LINE: not in the generated page:`, at
most ten, then `FILE: lines that differ from the generated page: N`.

## Exit codes

0 success; 1 the pages differ, or a file cannot be read or written; 2
usage error.

## Callers

* `tools/exprtables/CMakeLists.txt`: the build step of the target
  `expression_type_tables` (in the default build of the host side)
  generates the page into the build directory with `page --check`, so a
  committed page that differs fails the build; the target
  `expression_type_tables_update` writes the committed page after an
  intended change of the rules. The ctests `exprtables_page` (the
  committed page) and `exprtables_page_broken` (`page-broken.cmake`: a
  copy with a changed cell and one without a note must fail the check).

## Example

```
$ exprtables page --check page.md
page.md:138: differs from the generated page: | B | B | W | W | W | W | Q | F divfrac |
  generated: | B | B | W | W | W | W | Q divfrac | F divfrac |
page.md: lines that differ from the generated page: 1
```
