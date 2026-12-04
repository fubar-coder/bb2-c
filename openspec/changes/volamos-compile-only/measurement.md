# Measurement and checks

## volamos 0.25.0

Task 1.1, 2026-12-04, the volamos the user installed (`~/.local/bin/volamos`,
found through `PATH`).

`volamos --version` (exit 0) prints one line:

```
volamos 0.25.0
```

This is the line D5 parses: the first `X.Y.Z` of the first line,
`0.25.0`, at the minimum `VOLAMOS_VERSION_MIN` (no upper bound).

`volamos --help` (exit 0), the parts the change uses (quoted):

```
Usage: volamos [OPTIONS] <program> [GUEST_ARGS]...

  -V, --volume <NAME:hostdir>
          Map an Amiga volume NAME: onto a host directory (repeatable)

  -a, --assign <NAME:target[+target...]>
          Assign NAME: to one or more Amiga path targets, joined with '+' for a multi-assign search order (repeatable).

      --cwd <AMIGAPATH>
          Initial guest current directory. Default: the first -V volume's root if any -V was given, else the first -a assign's root, else "root:" (relying on --auto-assign to resolve it).

      --volumes-dir <HOSTDIR>
          Where the default SYS: volume lives on the host (default ~/.volamos.d/volumes); ignored with --no-defaults.

      --stack <SIZE>
          Guest stack size in bytes (default 65536); SIZE may be suffixed K (KiB) or M (MiB), e.g. 256K. Values below the runtime's minimum are silently clamped up to it, mirroring real AmigaOS's own stack-size clamp.

      --timeout <SECONDS>
          Stop the run after SECONDS of host (wall-clock) time, fractions allowed. volamos prints where the program was and exits 97, so a harness can tell a run that took too long from one that failed. A program blocked in a host call (reading the console, waiting on a socket) is ended a second later without the guest location.

      --no-config
          Read no config file at all: neither ./.volamos, <program-dir>/.volamos nor ~/.volamos. Only this command line and the built-in defaults apply, which makes a run reproducible on another machine.
```

The head of the help: "volamos exits with the guest program's own exit
code." Exit statuses measured beside the help:

| Call | Exit |
|---|---|
| `volamos --version`, `volamos --help` | 0 |
| a guest program | its own return code |
| `--timeout` or `--max-instructions` reached | 97 (help) |
| `volamos /nonexistent` (no program to load) | 98 |
| `volamos` without a program, `volamos --bogus x` (an unknown option) | 2 (the argument parser) |

The last row is not in D7: an argument list that this volamos refuses
ends with 2, which D7 reads as the compiler's return code 2. blitz2 and
tedstub return 0, 5, 10 or 20 and the argument lists are fixed in the
code, so such a run gives a compile without its RESULT line and the test
fails visibly (not silently passes); a later volamos that drops an option
the change uses would show up that way.
