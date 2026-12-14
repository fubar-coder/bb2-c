# Spec Delta

## Purpose

Says that the site documents the debugger module of the port on a page of its own, so that a user of the editor can learn what the debugger shows and does without reading the fixed-bug pages.

## ADDED Requirements

### Requirement: A page documents the debugger
The site SHALL have one page that documents the debugger module `defaultdbug` (an extension of the port, `docs/defaultdbug/README.md`): when it opens, the window and its gadgets, what each gadget does, and the differences to the debugger of Blitz Basic 2.1 that a user notices. It MAY have screenshots. It SHALL be linked from the pages that mention the debugger (the compared-with-original index, the page of the extensions and the page on runtime error checking and the debugger). It SHALL state only what the module does, as checked against `docs/defaultdbug/README.md` and the module's tests.

#### Scenario: A reader looks for the debugger
- **WHEN** a reader opens the page
- **THEN** it names the gadgets BRK, STP, OVR, SKP, TRC, RUN, `<<`, `>>`, EXC and EVL with what each does, and says where the module differs from the original's

#### Scenario: Fixed-bug pages
- **WHEN** a page of fixed bugs is built
- **THEN** it has no entry for a bug of the debugger (those issues have no row)
