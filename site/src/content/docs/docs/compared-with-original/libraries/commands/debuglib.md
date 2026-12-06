---
title: debuglib
description: The bugs of Blitz Basic 2 in the command library debuglib that the
  BB2 C port fixes.
sidebar:
  order: 17
aliases:
  - /docs/compared-with-original/fixed-bugs/libraries/commands/debuglib/
---

::fixed-bugs-library

## Other fixes {#other-fixes}

In the lists of this part, each point says first what the original did
and then what the port does, unless the introduction of a list says
otherwise.

### Debugger and runtime error checking {#debugger-fixes}

One more fix of this area changes what an existing program does:
[Runtime error checking in supervisor mode outside `SetInt`](/docs/compared-with-original/libraries/commands/rundebuglib/#supervisor-mode-traps).

* When the debugger evaluated an expression such as a short string, it
  showed the memory behind the string up to 256 characters; it shows only
  the characters of the string
  ([#126](https://github.com/fubar-coder/bb2-c/issues/126)).
* When the current position in a line lay right after a token, for
  example right after `Print`, the debugger marked the end of the line;
  it marks the right column in the source
  ([#127](https://github.com/fubar-coder/bb2-c/issues/127)).
* With the debugger module of the Blitz Basic 2 CD, `BLITZ2/DEFAULTDBUG`,
  COMPILE AND RUN of a program that calls a `Statement` or `Function`
  crashed at the first call on a 68000 or 68010, with an address error
  and a reset of the machine; on a later processor it could jump to a
  wrong address instead. That module is an older debugger that hands
  debuglib no flag for procedure calls, and debuglib took whatever was in
  the register as the flag's address. debuglib takes the flag and the
  procedure handlers only when the debugger passes them, so with this
  module the program runs without a procedure handler; the newer module
  in `EXTRAS/NEWDEBGGER` of the CD, which passes them, works as before.
  An executable was not affected
  ([#1266](https://github.com/fubar-coder/bb2-c/issues/1266)).

::fixed-bugs-library{part="elsewhere"}
