# Clean-up of the fix overview before the first release

Working data (D-050) for the clean-up of `site/data/fixoverview.yaml` the
user decided on 2026-12-14 (`rounds/first-release/decisions.md`,
"2026-12-14 #1380 level, showall analysis proposals", the two follow-ups).
Classified by the planning agent on 2026-12-14 against bb2-c `main` at
735c93dfc. The verdicts are proposals; the borderline rows are the
user's.

Status 2026-12-14 (after the user's answers, "Fix overview clean-up:
borderline rows and wording"): this copy is the change's working data
(D-050). The 30 borderline level-5 rows are now marked `out`; #1018 is
marked `keep` (a level-5 row, see the change's design). The counts below
are those before the answers; with them: 116 + 30 = 146 rows out.

## The user's words (2026-12-14), in order

1. "Die Liste in der Dokumentation soll folgenden Zweck haben: Änderungen
   an der Programmimersprache und den Libraries dokumentieren und
   entsprechend einsortieren, weil das Effekte sind, die bestehende
   Anwendungen negativ beeinflussen können. Im Grunde kann Stufe 5 weg."
2. "Vielleicht sollte man die Liste mal ausmisten und mindestens UI-Bugs
   entfernen. Ansonsten haben wir eine Verdopplung der Issue-Liste in der
   Dokumentation."
3. "Nachdem ich mir einige in Stufe 5 aufgeführte Issues angeschaut habe
   sollten Erweiterungen hier auftauchen - also Dinge, die jetzt
   funktionieren, die vorher nicht funktioniert haben. Alles andere, was
   keinen sichtbaren Effekt hat oder "nur" ein Fix in TED ist, kann raus
   aus der Liste. Bor dem Release."
4. (the page question, relayed by the coordinator) "Einträge auch von den
   Seiten entfernen": an issue that leaves the overview also leaves the
   pages of fixed bugs and does not go to `notRows`.

## Criteria applied

- Levels 1-4 stay, except fixes in TED (only #1018 is a TED row of level
  1-4; borderline).
- Level 5 stays when something now works that did not before and a user
  can see it: a crash or hang fixed, a wrong or missing result fixed, a
  command that failed now succeeds, a program that now runs on Kickstart
  1.x. A crash fix whose trigger is an error case (a missing library, an
  unopenable file, a program without runtime error checking) is kept as a
  crash fix.
- Level 5 goes out when it has no visible effect (a leak, a wrong free
  size, a library or device left open, a lock released twice, bytes that
  are only padding, a different call path), when its only effect is under
  out of memory or a file read error without a visible failure, or when
  it is a fix in TED (topic Editor, page `editor`).
- Borderline (the user decides): a crash that only happens under out of
  memory; a file or directory locked until reboot (visible only when the
  user tries to delete or rename it); fixes of blitz2 as a program and of
  the debugger (development environment, not the language and not a
  library, but not TED either); #1018 (level 4, Editor topic, a language
  rule). "Wrong visible result" includes the "Without runtime error
  checking ... carry their text" rows (the message now has its text).

## Counts (issues; the group row "Type System Changes" counts once, level 1 keep)

| Level | keep | out | borderline |
|---|---|---|---|
| 1 | 40 | 0 | 0 |
| 2 | 66 | 0 | 0 |
| 3 | 83 | 0 | 0 |
| 4 | 23 | 0 | 1 |
| 5 | 682 | 116 | 30 |

| Topic | keep | out | borderline |
|---|---|---|---|
| Compiler | 80 | 19 | 12 |
| Data structures | 31 | 3 | 0 |
| Editor | 0 | 49 | 1 |
| Files | 82 | 6 | 7 |
| Gadgets & menus | 49 | 3 | 2 |
| Graphics | 231 | 7 | 1 |
| Input | 42 | 1 | 0 |
| Numbers & dates | 43 | 0 | 0 |
| Sound | 98 | 7 | 0 |
| Strings | 32 | 0 | 0 |
| System | 173 | 18 | 8 |
| Windows & screens | 33 | 3 | 0 |

## Plan of the change (option (b), decided by the user)

The change goes through OpenSpec (one change, for example
`fixoverview-cleanup`): two main specs say every fixed bug gets a row and
a website entry (below), so the specs change with it.

### What is done

1. `site/data/fixoverview.yaml`: the 116 rows marked out leave `rows`
   (plus the borderline rows the user sends out). None of them is a
   highlight (D-053: the highlights 9, 324, 391, 421, 951, 1046 and the
   group "Type System Changes" all stay). No removed issue goes to
   `notRows`.
2. The pages of fixed bugs: every link to a removed issue leaves its page,
   with its entry (section, table row or list point). Page by page (out
   only; borderline in brackets if the user sends them out too):
   - `editor/index.md`: 49 of its 54 linked issues (+ #1018). Left: the
     two extensions #1377 and #1378 (notRows) and the cross-links to the
     library issues #157 and #1042 (freqlib rows, they stay).
   - `running-blitz2.md`: 10 of 20 (+ 9 borderline). If all borderline
     rows go too, only #1190 (the compiler crash at the end of the object
     buffer) is left.
   - `language.md` 5 of 44 (+3), `compiled-programs.md` 3 of 18 (+1),
     `expressions/index.md` 1 of 40.
   - 34 library pages lose 1 to 4 entries each (riarexxlib 4,
     neilsreqtoolslib 3, shapeslib 3, ...); none becomes empty from the
     out rows alone. With the borderline rows out, `debuglib.md` (3 of 3),
     `dhandlerlib.md` (1 of 1) and `memlib.md` (1 of 1) become empty, and
     `libraries/index.md` loses one list point (#305).
   - `important-fixes.mdx`: the list "In the editor" (lines 124-140, nine
     links to editor sections) goes; the sentence on the Component column
     ("ted for the editor") goes; `index.mdx` (lines 83-113): the
     editor's LinkCard and the sentence pointing to the editor page are
     reworded or go.
3. Pages that become empty or nearly empty, and what to do (Plan choice
   of the planning agent, see "Rating" below):
   - The editor page keeps only #1377 and #1378, which are extensions, not
     fixes. Proposed: move their two sections to `extensions.md` (the
     page of the port's extensions), delete `editor/index.md` (with an
     alias kept for the old URL), drop `"editor"` from `FIXPAGES` in
     `site/src/lib/fix-overview.mjs` (the check fails for a listed page
     that does not exist) and from the spec's list of detail pages, and
     drop #1377 and #1378 from `notRows` (extensions.md is not a page of
     fixed bugs, so they need no entry there). The Editor topic has no row
     left (unless #1018 stays): drop it from `topics`. The TED fixes stay
     documented in `docs/ted/deviations.md` (kind F) and in their issues.
   - If #1018 stays (borderline), it moves with its section to
     `language.md` (topic Strings or Compiler): it then is a language
     rule, not an editor fix; that departs from the recorded answer for
     #1018 (rounds/quick, 2026-11-21: topic Editor, page
     editor/#latin1-in-strings), so it is the user's.
   - `running-blitz2.md`: with only #1190 left, its section moves to
     `language.md` or `compiled-programs.md` and the page goes the same
     way as the editor page (FIXPAGES, spec, alias). If the borderline
     blitz2 rows stay, the page stays.
   - Library pages that become empty (only if their borderline rows go):
     delete the page; the libraries index and the command reference take
     their lists and badges from the rows, so they follow by themselves
     (to check in the build).
4. The level-5 text (`levels` in the YAML; `site/README.md` around line
   320; `important-fixes.mdx` "The five levels"; spec `site/fix-overview`,
   "Five severity levels"). The five-levels check of `fix-overview.mjs`
   needs no change: level 5 stays, only its meaning narrows. Proposed
   wording (the user approves it):
   - name: "Now works" (was "Fix without side effects")
   - text: "Something that failed with the original, such as a crash, a
     hang or a wrong result, now works. A program that never met the bug
     behaves as before."
   - The intro of `important-fixes.mdx` ("This page lists every fixed bug
     in one table") and the header comment of the YAML ("one per fixed
     original bug") are reworded to the new purpose: the fixes a program
     or its author can notice in the language and the libraries.
5. Specs (deltas in the change):
   - `site/fix-overview`: Purpose and "The overview lists the fixed
     original bugs" (now "one table row per fixed original bug"): only
     fixes of the language, the compiler's results and the libraries that
     a program or its author can notice; not fixes in TED, not fixes
     without a visible effect. "The detail pages stay": the list of pages
     without `editor` (and `running-blitz2` if it goes). "Five severity
     levels": level 5's name and scenario.
   - `testing/bug-fix-workflow`: the requirement "A fix SHALL also come
     with: ... an entry on the website page of fixed original bugs; and
     one row ..." gets the same condition.
6. Tests: `ctest --preset site` (the check runs on the build: every link
   on a remaining page of fixed bugs has a row); the check's own tests in
   `site/tests/fixoverview/` need no new case (no check changes) unless a
   page leaves FIXPAGES. No Amiga results change (rule 3 not touched).
7. Not in scope: the issues themselves (labels `fixed-in-port` stay),
   `docs/*/deviations.md`, the TED pages of the how-to sections, the
   highlights.

### Rating of the Plan choices

- Editor page: move #1377/#1378 to extensions.md and delete the page,
  instead of keeping an editor page with two extensions — what can go
  wrong: the user wants the editor extensions kept where readers of the
  editor look; undone by moving two sections back.
  `Point: editor page replaced by two sections on extensions.md — L2 Possible / I1 Low / E2 Reasoned → Monitor`
  Note: the page structure of the site was the user's in earlier rounds
  (rounds/tree, 2026-11-26); if the coordinator reads that as bearing on
  this case, it is step 2 and the user's.
- Running blitz2 page: same as above, only if its borderline rows go out.
  `Point: running-blitz2 page dissolved when one entry is left — L2 Possible / I1 Low / E2 Reasoned → Monitor`

## Rules that need new wording (proposal only; the user approves wording)

- CLAUDE.md rule 4, now: "Agents propose the severity (by the level texts
  in `site/data/fixoverview.yaml`) and the topic; the website entry, the
  overview row, the label `fixed-in-port` and the check after the push
  are the coordinator's."
  Proposed: "Agents propose whether the fix gets a website entry and an
  overview row (only a fix of the language, the compiler's results or a
  library that a program or its author can notice, not a fix in TED and
  not one without a visible effect) and, if it does, the severity (by the
  level texts in `site/data/fixoverview.yaml`) and the topic; the website
  entry and the overview row where there is one, the label
  `fixed-in-port` and the check after the push are the coordinator's."
- `docs/development.md`, "Fixing an original bug", step 3, now begins
  "the entry on the website page of fixed original bugs ...".
  Proposed beginning: "for a fix that a program or its author can notice
  in the language, the compiler's results or a library (not a fix in TED,
  not a fix without a visible effect such as a leak, a wrong free size,
  or a case only under out of memory or a read error; those keep their
  kind-F entry and their issue only): the entry on the website page of
  fixed original bugs ..."; the rest unchanged, without `editor/` (and
  `running-blitz2.md` if it goes) in its list of pages.
- Whether the purpose of the list is general (a `decisions.md` entry) is
  open in the round's decisions file ("Open: general (decisions.md)?");
  D-042: the clean-up "before the release" itself is a phase decision.

## The rows

### borderline

```
1018 | 4 | Editor | TED, literallib | keep | level 4 but listed under Editor: TED kept the letters, the compiler's rule (strings and comments only) is a language change
19 | 5 | Compiler | Compiler | out | lock kept until reboot (icon file of blitz2's Workbench start)
20 | 5 | Compiler | Compiler | out | blitz2 program (Workbench start), not language or library
21 | 5 | Compiler | Compiler | out | blitz2 program (start directory at its end)
22 | 5 | Compiler | Compiler | out | blitz2 program (return code to the shell)
23 | 5 | Compiler | Compiler | out | blitz2 program (busy pointer)
28 | 5 | Compiler | Compiler | out | blitz2 program (crash on a long userlibs directory name)
34 | 5 | Compiler | Compiler | out | every compile freed foreign memory; no failure seen
67 | 5 | Files | audiolib | out | file locked until reboot after a load error
126 | 5 | System | debuglib | out | debugger (development environment)
127 | 5 | System | debuglib | out | debugger (development environment)
158 | 5 | Files | freqlib | out | directories locked until reboot
174 | 5 | Gadgets & menus | gtlib | out | leak, but the fixed unchecked room could overflow with many labels
177 | 5 | Files | iffiolib | out | hang or wrong data only on a read error
305 | 5 | System | wbstartuplib | out | crash only without memory for Workbench arguments
337 | 5 | Compiler | Compiler | out | blitz2 program (crash when started from the Workbench)
409 | 5 | System | dhandlerlib | out | debugger start (development environment)
467 | 5 | Gadgets & menus | popupwinlib | out | crash only without memory for a menu level
619 | 5 | Files | ridoslib | out | write to address 0 only when memory is short
756 | 5 | System | rimisclib | out | read to address 0 only when memory is short
888 | 5 | Graphics | ridisplaylib | out | crash only without chip memory
905 | 5 | System | rimapshapeslib | out | write to address 0 only without memory
980 | 5 | Compiler | Compiler | out | compile progress bar drawn by TED; crash on wide RTG screens
1053 | 5 | Files | bitmaplib, screenslib | out | file locked until reboot after a load error
1065 | 5 | Files | bitmaplib, screenslib, shapeslib | out | file locked until reboot after a load error
1071 | 5 | System | memlib | out | crash after a caught out-of-memory error
1072 | 5 | Files | shapeslib | out | file locked until reboot after a load error
1175 | 5 | Compiler | Compiler | out | blitz2 program: a library file without relocations now loads
1266 | 5 | System | debuglib | out | debugger module: crash of a program run from the editor
1270 | 5 | Compiler | Compiler | out | debugger direct mode (development environment), crash fixed
1273 | 5 | Compiler | Compiler | out | debug info in executables: symbols differ, seen only in a debugger
```

### out

```
1 | 5 | Compiler | Compiler | out | leak: freed with a wrong size
3 | 5 | Compiler | Compiler | out | file read error handled
8 | 5 | Compiler | Compiler | out | out of memory only: write to address 0 at blitz2's start, nothing seen
13 | 5 | Compiler | Compiler | out | no visible effect: constant instead of run-time conversion, same value
14 | 5 | Compiler | Compiler | out | leak under a full object buffer
25 | 5 | Compiler | Compiler | out | out of memory only: requester left open
26 | 5 | Compiler | Compiler | out | leak at blitz2's end
27 | 5 | Compiler | Compiler | out | file examine error handled
32 | 5 | Compiler | Compiler | out | out of memory only (the original never reached it)
38 | 5 | Compiler | Compiler | out | file lock kept after an IncBin error
63 | 5 | Files | asllib | out | leak until program end
68 | 5 | Sound | audiolib | out | leak: sample never freed
150 | 5 | Graphics | fontlib | out | font left open after an error
154 | 5 | Files | freqlib | out | libraries opened per call, never closed
163 | 5 | Gadgets & menus | gadgetslib | out | leak until program end
198 | 5 | Graphics | intuifontlib | out | leak
259 | 5 | System | seriallib | out | device left open when no signal (rare)
267 | 5 | Graphics | shapeslib | out | loaded shapes never freed
268 | 5 | Graphics | shapeslib | out | leak: copy never freed
269 | 5 | Graphics | shapeslib | out | next shape never freed
278 | 5 | Sound | speaklib | out | closes an unopened device at the end when one is missing; nothing seen
296 | 5 | Sound | trackerlib | out | leak and lock kept on an error
306 | 5 | System | wbstartuplib | out | library use count
318 | 5 | Windows & screens | windowslib | out | leak
340 | 5 | Editor | TED | out | fix in TED
346 | 5 | Editor | TED | out | fix in TED
347 | 5 | Editor | TED | out | fix in TED
348 | 5 | Editor | TED | out | fix in TED
349 | 5 | Editor | TED | out | fix in TED
351 | 5 | Editor | TED | out | fix in TED
352 | 5 | Editor | TED | out | fix in TED
353 | 5 | Editor | TED | out | fix in TED
354 | 5 | Editor | TED | out | fix in TED
355 | 5 | Editor | TED | out | fix in TED
356 | 5 | Editor | TED | out | fix in TED
357 | 5 | Editor | TED | out | fix in TED
358 | 5 | Editor | TED | out | fix in TED
359 | 5 | Editor | TED | out | fix in TED
361 | 5 | Editor | TED | out | fix in TED
362 | 5 | Editor | TED | out | fix in TED
364 | 5 | Editor | TED | out | fix in TED
365 | 5 | Editor | TED | out | fix in TED
366 | 5 | Editor | TED | out | fix in TED
367 | 5 | Editor | TED | out | fix in TED
368 | 5 | Editor | TED | out | fix in TED
369 | 5 | Compiler | Compiler | out | out of memory only: cleanup of a compile
370 | 5 | Editor | TED | out | fix in TED
371 | 5 | Editor | TED | out | fix in TED
372 | 5 | Editor | TED | out | fix in TED
373 | 5 | Editor | TED | out | fix in TED
374 | 5 | Editor | TED | out | fix in TED
375 | 5 | Editor | TED | out | fix in TED
376 | 5 | Editor | TED | out | fix in TED
377 | 5 | Editor | TED | out | fix in TED
378 | 5 | Editor | TED | out | fix in TED
379 | 5 | Editor | TED | out | fix in TED
380 | 5 | Editor | TED | out | fix in TED
382 | 5 | Editor | TED | out | fix in TED
383 | 5 | Editor | TED | out | fix in TED
384 | 5 | Editor | TED | out | fix in TED
385 | 5 | Editor | TED | out | fix in TED
386 | 5 | Editor | TED | out | fix in TED
387 | 5 | Editor | TED | out | fix in TED
388 | 5 | Editor | TED | out | fix in TED
389 | 5 | Editor | TED | out | fix in TED
444 | 5 | Sound | ciatrklib | out | lock released twice after a read error; nothing seen
454 | 5 | Windows & screens | neilsreqtoolslib | out | no visible effect (the row says so)
458 | 5 | Windows & screens | neilsreqtoolslib | out | leak per cancelled call
460 | 5 | System | neilsreqtoolslib | out | leak when the start fails (rare)
495 | 5 | Data structures | riamosfunclib | out | banks not freed beyond 65536
526 | 5 | System | riapplib | out | libraries left open when one is missing (rare)
530 | 5 | System | riarexxlib | out | leak
533 | 5 | System | riarexxlib | out | out of memory only
546 | 5 | System | riarexxlib | out | leak
557 | 5 | System | ricommoditieslib | out | leak at program end
561 | 5 | System | ricommoditieslib | out | system memory leak per message
602 | 5 | System | ridatatypeslib | out | libraries left open without datatypes.library (rare)
621 | 5 | Files | ridoslib | out | leak of failed notifications
690 | 5 | Gadgets & menus | rigtmenulib | out | library left open at the end
695 | 5 | Gadgets & menus | rigtmenulib | out | leak
731 | 5 | Data structures | rilinkedlistlib | out | leak
734 | 5 | Data structures | rilinkedlistlib | out | leak
757 | 5 | System | rimisclib | out | leak
810 | 5 | Graphics | rishapeslib | out | chip memory leak per reload
834 | 5 | System | ristonecrackerlib | out | library open count
835 | 5 | Files | ristonecrackerlib | out | lock released twice; nothing seen
850 | 5 | Files | ritooltypeslib | out | leak until reboot
874 | 5 | System | rizonejoylib | out | out of memory only
876 | 5 | Input | rizonejoylib | out | out of memory only: return value
885 | 5 | System | richunkylib | out | leak
891 | 5 | System | ridisplaylib | out | leak of copper lists
894 | 5 | System | rimapeditorlib | out | leak
911 | 5 | System | risnowlib | out | leak
915 | 5 | Graphics | riwbspritelib | out | chip memory leak on a refused change
925 | 5 | Sound | risoundlib2 | out | leak
930 | 5 | Sound | risoundlib2 | out | leak of a requester per call
950 | 5 | Sound | audiolib | out | leak on a failed DiskPlay
969 | 5 | Compiler | Compiler | out | no visible effect: pad bytes zero
970 | 5 | Compiler | Compiler | out | no visible effect: resident file bytes zero
993 | 5 | Compiler | Compiler | out | file read error handled
994 | 5 | Compiler | Compiler | out | leak on a compile error
1005 | 5 | Editor | TED | out | fix in TED
1006 | 5 | Editor | TED | out | fix in TED
1007 | 5 | Editor | TED | out | fix in TED
1008 | 5 | Editor | TED | out | fix in TED
1009 | 5 | Editor | TED | out | fix in TED
1010 | 5 | Editor | TED | out | fix in TED
1011 | 5 | Editor | TED | out | fix in TED
1012 | 5 | Editor | TED | out | fix in TED
1017 | 5 | Editor | TED | out | fix in TED
1048 | 5 | Compiler | Compiler | out | no visible effect: call without the extra stub
1092 | 5 | Files | rireqlib | out | cached directory left allocated
1093 | 5 | System | riarexxlib | out | library left open at the end
1184 | 5 | Compiler | Compiler | out | no visible effect: executable's last pad word zero
1203 | 5 | Compiler | Compiler | out | leak on a compile error in a macro line
1204 | 5 | Compiler | Compiler | out | leak in direct mode
```

### keep

```
9 | 1 | Compiler | Compiler | keep | level 1 (changes behaviour of existing programs)
48 | 1 | System | arexxlib | keep | level 1 (changes behaviour of existing programs)
96 | 1 | Input | brexxlib | keep | level 1 (changes behaviour of existing programs)
212 | 1 | Sound | medlib | keep | level 1 (changes behaviour of existing programs)
254 | 1 | System | seriallib | keep | level 1 (changes behaviour of existing programs)
255 | 1 | System | seriallib | keep | level 1 (changes behaviour of existing programs)
277 | 1 | Strings | speaklib | keep | level 1 (changes behaviour of existing programs)
324 | 1 | Graphics | displaylib | keep | level 1 (changes behaviour of existing programs)
391 | 1 | Graphics | 2dlib | keep | level 1 (changes behaviour of existing programs)
421 | 1 | Graphics | polylib | keep | level 1 (changes behaviour of existing programs)
425 | 1 | Graphics | bb_blitlib | keep | level 1 (changes behaviour of existing programs)
457 | 1 | Windows & screens | neilsreqtoolslib | keep | level 1 (changes behaviour of existing programs)
483 | 1 | Data structures | riamosfunclib | keep | level 1 (changes behaviour of existing programs)
518 | 1 | System | riapplib | keep | level 1 (changes behaviour of existing programs)
543 | 1 | System | riarexxlib | keep | level 1 (changes behaviour of existing programs)
560 | 1 | System | ricommoditieslib | keep | level 1 (changes behaviour of existing programs)
590 | 1 | Graphics | ricopperfxlib | keep | level 1 (changes behaviour of existing programs)
592 | 1 | Graphics | ricopperfxlib | keep | level 1 (changes behaviour of existing programs)
593 | 1 | Graphics | ricopperfxlib | keep | level 1 (changes behaviour of existing programs)
600 | 1 | Graphics | ridatatypeslib | keep | level 1 (changes behaviour of existing programs)
672 | 1 | Graphics | rifxlib | keep | level 1 (changes behaviour of existing programs)
683 | 1 | Graphics | rigfxlib | keep | level 1 (changes behaviour of existing programs)
769 | 1 | Graphics | ripacklib | keep | level 1 (changes behaviour of existing programs)
802 | 1 | System | riseriallib | keep | level 1 (changes behaviour of existing programs)
851 | 1 | Files | ritooltypeslib | keep | level 1 (changes behaviour of existing programs)
853 | 1 | Files | ritooltypeslib | keep | level 1 (changes behaviour of existing programs)
859 | 1 | System | ritrackdisklib | keep | level 1 (changes behaviour of existing programs)
G:978+1177+1178+1179+1182+1183+1188+1209+1216+1227+1231+1238+1298+1318+1321+1327+1334 | 1 | Compiler | Compiler | keep | level 1 (changes behaviour of existing programs)
1046 | 1 | Graphics | shapeslib | keep | level 1 (changes behaviour of existing programs)
1055 | 1 | Graphics | shapeslib | keep | level 1 (changes behaviour of existing programs)
1069 | 1 | System | rundebuglib, debuglib, errtraplib | keep | level 1 (changes behaviour of existing programs)
1082 | 1 | Files | riamosfunclib | keep | level 1 (changes behaviour of existing programs)
1085 | 1 | System | rinonvolatilelib | keep | level 1 (changes behaviour of existing programs)
1102 | 1 | System | riapplib | keep | level 1 (changes behaviour of existing programs)
1158 | 1 | System | rifastseriallib | keep | level 1 (changes behaviour of existing programs)
1167 | 1 | System | rilesdebuglib | keep | level 1 (changes behaviour of existing programs)
1187 | 1 | Compiler | Compiler | keep | level 1 (changes behaviour of existing programs)
1189 | 1 | Numbers & dates | mathtranslib | keep | level 1 (changes behaviour of existing programs)
1202 | 1 | Compiler | Compiler | keep | level 1 (changes behaviour of existing programs)
1328 | 1 | Compiler | Compiler | keep | level 1 (changes behaviour of existing programs)
43 | 2 | System | rundebuglib | keep | level 2 (changes behaviour of existing programs)
97 | 2 | Input | brexxlib | keep | level 2 (changes behaviour of existing programs)
98 | 2 | Input | brexxlib | keep | level 2 (changes behaviour of existing programs)
103 | 2 | Input | brexxlib | keep | level 2 (changes behaviour of existing programs)
292 | 2 | Sound | trackerlib | keep | level 2 (changes behaviour of existing programs)
408 | 2 | Input | blitzkeyslib | keep | level 2 (changes behaviour of existing programs)
426 | 2 | Graphics | bb_blitlib | keep | level 2 (changes behaviour of existing programs)
431 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
435 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
438 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
445 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
447 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
450 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
452 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
455 | 2 | Windows & screens | neilsreqtoolslib | keep | level 2 (changes behaviour of existing programs)
456 | 2 | Files | neilsreqtoolslib | keep | level 2 (changes behaviour of existing programs)
472 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
473 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
474 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
475 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
478 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
479 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
482 | 2 | Sound | ciatrklib, ritrackerlib | keep | level 2 (changes behaviour of existing programs)
567 | 2 | Sound | ritrackerlib | keep | level 2 (changes behaviour of existing programs)
568 | 2 | Sound | ritrackerlib | keep | level 2 (changes behaviour of existing programs)
569 | 2 | Sound | ritrackerlib | keep | level 2 (changes behaviour of existing programs)
572 | 2 | Sound | ritrackerlib | keep | level 2 (changes behaviour of existing programs)
573 | 2 | Sound | ritrackerlib | keep | level 2 (changes behaviour of existing programs)
577 | 2 | Sound | ricompactdisclib | keep | level 2 (changes behaviour of existing programs)
584 | 2 | Sound | ricompactdisclib | keep | level 2 (changes behaviour of existing programs)
588 | 2 | Graphics | ricopperfxlib | keep | level 2 (changes behaviour of existing programs)
616 | 2 | System | ridisasmlib | keep | level 2 (changes behaviour of existing programs)
649 | 2 | System | rifastseriallib | keep | level 2 (changes behaviour of existing programs)
650 | 2 | System | rifastseriallib | keep | level 2 (changes behaviour of existing programs)
657 | 2 | Graphics | rifnslib | keep | level 2 (changes behaviour of existing programs)
661 | 2 | Graphics | rifnslib | keep | level 2 (changes behaviour of existing programs)
662 | 2 | Graphics | rifnslib | keep | level 2 (changes behaviour of existing programs)
668 | 2 | Graphics | rifxlib | keep | level 2 (changes behaviour of existing programs)
704 | 2 | Strings | rilesdebuglib | keep | level 2 (changes behaviour of existing programs)
706 | 2 | Graphics | rilesdebuglib | keep | level 2 (changes behaviour of existing programs)
713 | 2 | System | rilesdebuglib | keep | level 2 (changes behaviour of existing programs)
770 | 2 | Files | ripacklib | keep | level 2 (changes behaviour of existing programs)
771 | 2 | Graphics | ripacklib | keep | level 2 (changes behaviour of existing programs)
775 | 2 | Graphics | ripacklib | keep | level 2 (changes behaviour of existing programs)
787 | 2 | Files | rireqlib | keep | level 2 (changes behaviour of existing programs)
792 | 2 | System | riseriallib | keep | level 2 (changes behaviour of existing programs)
798 | 2 | System | riseriallib | keep | level 2 (changes behaviour of existing programs)
857 | 2 | System | ritrackdisklib | keep | level 2 (changes behaviour of existing programs)
866 | 2 | Input | rizonejoylib | keep | level 2 (changes behaviour of existing programs)
867 | 2 | Input | rizonejoylib | keep | level 2 (changes behaviour of existing programs)
875 | 2 | Input | rizonejoylib | keep | level 2 (changes behaviour of existing programs)
880 | 2 | Input | rizonejoylib | keep | level 2 (changes behaviour of existing programs)
918 | 2 | Graphics | riwbspritelib | keep | level 2 (changes behaviour of existing programs)
920 | 2 | Graphics | riwbspritelib | keep | level 2 (changes behaviour of existing programs)
921 | 2 | Graphics | riwbspritelib | keep | level 2 (changes behaviour of existing programs)
951 | 2 | Graphics | displaylib | keep | level 2 (changes behaviour of existing programs)
982 | 2 | Sound | ricompactdisclib | keep | level 2 (changes behaviour of existing programs)
984 | 2 | Files | rifnslib | keep | level 2 (changes behaviour of existing programs)
985 | 2 | Sound | audiolib | keep | level 2 (changes behaviour of existing programs)
1067 | 2 | Sound | medlib | keep | level 2 (changes behaviour of existing programs)
1076 | 2 | Sound | ciatrklib | keep | level 2 (changes behaviour of existing programs)
1078 | 2 | Windows & screens | neilsreqtoolslib | keep | level 2 (changes behaviour of existing programs)
1095 | 2 | System | riarexxlib | keep | level 2 (changes behaviour of existing programs)
1128 | 2 | Graphics | rifnslib | keep | level 2 (changes behaviour of existing programs)
1382 | 2 | Gadgets & menus | menuslib | keep | level 2 (changes behaviour of existing programs)
1383 | 2 | Gadgets & menus | windowslib | keep | level 2 (changes behaviour of existing programs)
51 | 3 | System | arexxlib | keep | level 3 (changes behaviour of existing programs)
58 | 3 | Data structures | arrayslib | keep | level 3 (changes behaviour of existing programs)
74 | 3 | Graphics | bblitlib | keep | level 3 (changes behaviour of existing programs)
78 | 3 | Graphics | bitmaplib | keep | level 3 (changes behaviour of existing programs)
82 | 3 | Gadgets & menus | blitzoslib | keep | level 3 (changes behaviour of existing programs)
83 | 3 | Gadgets & menus | blitzoslib | keep | level 3 (changes behaviour of existing programs)
110 | 3 | Graphics | collslib | keep | level 3 (changes behaviour of existing programs)
165 | 3 | Gadgets & menus | gadgetslib | keep | level 3 (changes behaviour of existing programs)
167 | 3 | Gadgets & menus | gadgetslib, shapeslib | keep | level 3 (changes behaviour of existing programs)
182 | 3 | Graphics | iffmakelib | keep | level 3 (changes behaviour of existing programs)
187 | 3 | Graphics | bitmaplib, screenslib | keep | level 3 (changes behaviour of existing programs)
200 | 3 | Numbers & dates | ldivlib | keep | level 3 (changes behaviour of existing programs)
210 | 3 | Sound | medlib | keep | level 3 (changes behaviour of existing programs)
214 | 3 | Strings | memacclib | keep | level 3 (changes behaviour of existing programs)
243 | 3 | Graphics | shapeslib, qblitlib | keep | level 3 (changes behaviour of existing programs)
263 | 3 | Graphics | shapeslib | keep | level 3 (changes behaviour of existing programs)
281 | 3 | Graphics | spriteslib | keep | level 3 (changes behaviour of existing programs)
287 | 3 | Strings | stringfunclib | keep | level 3 (changes behaviour of existing programs)
288 | 3 | Strings | stringfunclib | keep | level 3 (changes behaviour of existing programs)
298 | 3 | System | utillib | keep | level 3 (changes behaviour of existing programs)
320 | 3 | Windows & screens | windowslib | keep | level 3 (changes behaviour of existing programs)
326 | 3 | Graphics | iffmakelib | keep | level 3 (changes behaviour of existing programs)
330 | 3 | Graphics | fadelib | keep | level 3 (changes behaviour of existing programs)
331 | 3 | Graphics | fadelib | keep | level 3 (changes behaviour of existing programs)
393 | 3 | Graphics | bitmaplib, scrolllib, 2dlib, polylib | keep | level 3 (changes behaviour of existing programs)
395 | 3 | Graphics | 2dlib, polylib | keep | level 3 (changes behaviour of existing programs)
396 | 3 | Graphics | 2dlib | keep | level 3 (changes behaviour of existing programs)
414 | 3 | Graphics | displaylib | keep | level 3 (changes behaviour of existing programs)
417 | 3 | Graphics | polylib | keep | level 3 (changes behaviour of existing programs)
422 | 3 | Graphics | polylib | keep | level 3 (changes behaviour of existing programs)
428 | 3 | Graphics | bb_blitlib | keep | level 3 (changes behaviour of existing programs)
429 | 3 | Graphics | bb_blitlib | keep | level 3 (changes behaviour of existing programs)
436 | 3 | Sound | ciatrklib | keep | level 3 (changes behaviour of existing programs)
514 | 3 | Graphics | rianimlib | keep | level 3 (changes behaviour of existing programs)
564 | 3 | Input | ricommoditieslib | keep | level 3 (changes behaviour of existing programs)
578 | 3 | Sound | ricompactdisclib | keep | level 3 (changes behaviour of existing programs)
583 | 3 | Sound | ricompactdisclib | keep | level 3 (changes behaviour of existing programs)
586 | 3 | Sound | ricompactdisclib | keep | level 3 (changes behaviour of existing programs)
589 | 3 | Graphics | ricopperfxlib | keep | level 3 (changes behaviour of existing programs)
626 | 3 | Files | ridoslib | keep | level 3 (changes behaviour of existing programs)
664 | 3 | Graphics | rifnslib | keep | level 3 (changes behaviour of existing programs)
666 | 3 | Graphics | rifnslib | keep | level 3 (changes behaviour of existing programs)
669 | 3 | Graphics | rifxlib | keep | level 3 (changes behaviour of existing programs)
674 | 3 | Graphics | rifxlib | keep | level 3 (changes behaviour of existing programs)
676 | 3 | Graphics | rifxlib | keep | level 3 (changes behaviour of existing programs)
677 | 3 | Graphics | rigfxlib | keep | level 3 (changes behaviour of existing programs)
679 | 3 | Graphics | rigfxlib | keep | level 3 (changes behaviour of existing programs)
684 | 3 | Graphics | rigfxlib | keep | level 3 (changes behaviour of existing programs)
685 | 3 | Graphics | rigfxlib | keep | level 3 (changes behaviour of existing programs)
686 | 3 | Graphics | rigfxlib | keep | level 3 (changes behaviour of existing programs)
700 | 3 | Strings | rilesdebuglib | keep | level 3 (changes behaviour of existing programs)
707 | 3 | Graphics | rilesdebuglib | keep | level 3 (changes behaviour of existing programs)
732 | 3 | Data structures | rilinkedlistlib | keep | level 3 (changes behaviour of existing programs)
748 | 3 | Windows & screens | rimisclib | keep | level 3 (changes behaviour of existing programs)
887 | 3 | Graphics | richunkylib | keep | level 3 (changes behaviour of existing programs)
893 | 3 | Graphics | rimapeditorlib | keep | level 3 (changes behaviour of existing programs)
895 | 3 | Graphics | rimapeditorlib | keep | level 3 (changes behaviour of existing programs)
900 | 3 | Graphics | rimapeditorlib | keep | level 3 (changes behaviour of existing programs)
903 | 3 | Graphics | rimapshapeslib | keep | level 3 (changes behaviour of existing programs)
904 | 3 | Graphics | rimapshapeslib | keep | level 3 (changes behaviour of existing programs)
906 | 3 | Graphics | rimapshapeslib | keep | level 3 (changes behaviour of existing programs)
913 | 3 | Graphics | risnowlib | keep | level 3 (changes behaviour of existing programs)
916 | 3 | Graphics | riwbspritelib | keep | level 3 (changes behaviour of existing programs)
917 | 3 | Graphics | riwbspritelib | keep | level 3 (changes behaviour of existing programs)
922 | 3 | Graphics | riwbspritelib | keep | level 3 (changes behaviour of existing programs)
947 | 3 | Graphics | rifxlib | keep | level 3 (changes behaviour of existing programs)
961 | 3 | Windows & screens | windowslib | keep | level 3 (changes behaviour of existing programs)
988 | 3 | Graphics | spriteslib | keep | level 3 (changes behaviour of existing programs)
1031 | 3 | Input | editlib | keep | level 3 (changes behaviour of existing programs)
1037 | 3 | Data structures | arrayslib | keep | level 3 (changes behaviour of existing programs)
1039 | 3 | Windows & screens | screenslib | keep | level 3 (changes behaviour of existing programs)
1041 | 3 | System | utillib | keep | level 3 (changes behaviour of existing programs)
1043 | 3 | Gadgets & menus | blitzoslib | keep | level 3 (changes behaviour of existing programs)
1047 | 3 | Graphics | shapeslib, shapetrixlib | keep | level 3 (changes behaviour of existing programs)
1077 | 3 | Graphics | bb_blitlib | keep | level 3 (changes behaviour of existing programs)
1089 | 3 | Gadgets & menus | rigtmenulib | keep | level 3 (changes behaviour of existing programs)
1097 | 3 | System | riapplib | keep | level 3 (changes behaviour of existing programs)
1114 | 3 | Data structures | ribbmaplib | keep | level 3 (changes behaviour of existing programs)
1122 | 3 | Graphics | rianimlib | keep | level 3 (changes behaviour of existing programs)
1131 | 3 | Graphics | rifxlib | keep | level 3 (changes behaviour of existing programs)
1152 | 3 | Graphics | rimapeditorlib | keep | level 3 (changes behaviour of existing programs)
1201 | 3 | System | intlib | keep | level 3 (changes behaviour of existing programs)
1249 | 3 | Graphics | shapeslib | keep | level 3 (changes behaviour of existing programs)
7 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
16 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
17 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
29 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
30 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
31 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
37 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
39 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
325 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
336 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
940 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
964 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
973 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
974 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
997 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1044 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1084 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1185 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1248 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1269 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1294 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1348 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
1365 | 4 | Compiler | Compiler | keep | level 4 (changes behaviour of existing programs)
6 | 5 | System | rundebuglib | keep | wrong or missing visible result fixed: now works
10 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
11 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
15 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
35 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
36 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
42 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
44 | 5 | System | deflibs | keep | crash, hang or memory overwrite fixed: now works
45 | 5 | System | deflibs | keep | crash, hang or memory overwrite fixed: now works
46 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
49 | 5 | System | arexxlib | keep | crash, hang or memory overwrite fixed: now works
50 | 5 | System | arexxlib | keep | crash, hang or memory overwrite fixed: now works
52 | 5 | System | arexxlib | keep | wrong or missing visible result fixed: now works
53 | 5 | System | arexxlib | keep | wrong or missing visible result fixed: now works
55 | 5 | System | arexxlib | keep | wrong or missing visible result fixed: now works
56 | 5 | System | arexxlib | keep | crash, hang or memory overwrite fixed: now works
57 | 5 | System | arexxlib | keep | wrong or missing visible result fixed: now works
59 | 5 | Data structures | arrayslib | keep | crash, hang or memory overwrite fixed: now works
60 | 5 | Windows & screens | asllib | keep | wrong or missing visible result fixed: now works
61 | 5 | Files | asllib | keep | crash, hang or memory overwrite fixed: now works
62 | 5 | Files | asllib | keep | wrong or missing visible result fixed: now works
64 | 5 | Files | asllib | keep | wrong or missing visible result fixed: now works
66 | 5 | Sound | audiolib | keep | wrong or missing visible result fixed: now works
69 | 5 | Sound | audiolib | keep | crash, hang or memory overwrite fixed: now works
70 | 5 | System | audiolib | keep | crash, hang or memory overwrite fixed: now works
72 | 5 | Files | banklib | keep | wrong or missing visible result fixed: now works
76 | 5 | Graphics | bitmaplib | keep | wrong or missing visible result fixed: now works
79 | 5 | Graphics | bitmaplib | keep | wrong or missing visible result fixed: now works
80 | 5 | Graphics | bitmaplib | keep | wrong or missing visible result fixed: now works
81 | 5 | Gadgets & menus | blitzoslib | keep | wrong or missing visible result fixed: now works
84 | 5 | Gadgets & menus | blitzoslib | keep | crash, hang or memory overwrite fixed: now works
85 | 5 | Gadgets & menus | blitzoslib | keep | crash, hang or memory overwrite fixed: now works
87 | 5 | Gadgets & menus | blitzoslib | keep | crash, hang or memory overwrite fixed: now works
89 | 5 | Gadgets & menus | blitzoslib | keep | wrong or missing visible result fixed: now works
90 | 5 | Gadgets & menus | blitzoslib | keep | crash, hang or memory overwrite fixed: now works
91 | 5 | Gadgets & menus | blitzoslib | keep | wrong or missing visible result fixed: now works
94 | 5 | Gadgets & menus | blitzoslib | keep | wrong or missing visible result fixed: now works
95 | 5 | Input | brexxlib | keep | wrong or missing visible result fixed: now works
99 | 5 | Input | brexxlib | keep | crash, hang or memory overwrite fixed: now works
100 | 5 | Input | brexxlib | keep | crash, hang or memory overwrite fixed: now works
101 | 5 | Input | brexxlib | keep | wrong or missing visible result fixed: now works
102 | 5 | Input | brexxlib | keep | wrong or missing visible result fixed: now works
104 | 5 | Input | brexxlib | keep | crash, hang or memory overwrite fixed: now works
115 | 5 | Files | crunchlib | keep | crash, hang or memory overwrite fixed: now works
117 | 5 | Files | crunchlib | keep | crash, hang or memory overwrite fixed: now works
118 | 5 | Files | crunchlib | keep | wrong or missing visible result fixed: now works
120 | 5 | Numbers & dates | datelib | keep | wrong or missing visible result fixed: now works
121 | 5 | Numbers & dates | datelib | keep | crash, hang or memory overwrite fixed: now works
122 | 5 | Numbers & dates | datelib | keep | wrong or missing visible result fixed: now works
123 | 5 | Numbers & dates | datelib | keep | wrong or missing visible result fixed: now works
124 | 5 | Numbers & dates | datelib | keep | wrong or missing visible result fixed: now works
125 | 5 | Numbers & dates | datelib | keep | crash, hang or memory overwrite fixed: now works
128 | 5 | Input | editlib | keep | wrong or missing visible result fixed: now works
129 | 5 | Input | editlib | keep | crash, hang or memory overwrite fixed: now works
132 | 5 | Input | editlib | keep | wrong or missing visible result fixed: now works
134 | 5 | Graphics | fadelib | keep | wrong or missing visible result fixed: now works
135 | 5 | Graphics | fadelib | keep | wrong or missing visible result fixed: now works
138 | 5 | Files | fileiolib | keep | wrong or missing visible result fixed: now works
140 | 5 | Files | fileiolib | keep | wrong or missing visible result fixed: now works
144 | 5 | Files | fileiolib | keep | wrong or missing visible result fixed: now works
146 | 5 | Numbers & dates | floatquicklib | keep | wrong or missing visible result fixed: now works
147 | 5 | Numbers & dates | floatquicklib | keep | wrong or missing visible result fixed: now works
148 | 5 | Graphics | fontlib | keep | wrong or missing visible result fixed: now works
153 | 5 | Files | freqlib | keep | wrong or missing visible result fixed: now works
156 | 5 | Files | freqlib | keep | crash, hang or memory overwrite fixed: now works
157 | 5 | Files | freqlib | keep | wrong or missing visible result fixed: now works
159 | 5 | Files | freqlib | keep | crash, hang or memory overwrite fixed: now works
160 | 5 | Files | freqlib | keep | crash, hang or memory overwrite fixed: now works
161 | 5 | Files | freqlib | keep | wrong or missing visible result fixed: now works
164 | 5 | Gadgets & menus | gadgetslib | keep | crash, hang or memory overwrite fixed: now works
168 | 5 | Gadgets & menus | gtlib | keep | wrong or missing visible result fixed: now works
169 | 5 | Gadgets & menus | gtlib | keep | wrong or missing visible result fixed: now works
171 | 5 | Gadgets & menus | gtlib | keep | crash, hang or memory overwrite fixed: now works
172 | 5 | Gadgets & menus | gtlib | keep | wrong or missing visible result fixed: now works
173 | 5 | Gadgets & menus | gtlib | keep | crash, hang or memory overwrite fixed: now works
179 | 5 | Files | iffiolib | keep | crash, hang or memory overwrite fixed: now works
180 | 5 | Graphics | iffmakelib | keep | crash, hang or memory overwrite fixed: now works
183 | 5 | Graphics | iffmakelib | keep | crash, hang or memory overwrite fixed: now works
184 | 5 | Graphics | iffmakelib | keep | wrong or missing visible result fixed: now works
185 | 5 | System | iffmakelib | keep | crash, hang or memory overwrite fixed: now works
186 | 5 | Graphics | ilbmifflib | keep | crash, hang or memory overwrite fixed: now works
188 | 5 | Graphics | bitmaplib, screenslib | keep | crash, hang or memory overwrite fixed: now works
189 | 5 | Graphics | ilbmifflib | keep | wrong or missing visible result fixed: now works
190 | 5 | Graphics | ilbmifflib | keep | crash, hang or memory overwrite fixed: now works
191 | 5 | Graphics | ilbmifflib | keep | wrong or missing visible result fixed: now works
192 | 5 | System | ilbmifflib | keep | crash, hang or memory overwrite fixed: now works
193 | 5 | Input | inputoutputlib | keep | wrong or missing visible result fixed: now works
197 | 5 | Graphics | intuifontlib | keep | crash, hang or memory overwrite fixed: now works
199 | 5 | Numbers & dates | lmullib | keep | wrong or missing visible result fixed: now works
201 | 5 | Data structures | linklistlib | keep | wrong or missing visible result fixed: now works
202 | 5 | System | mathtranslib | keep | crash, hang or memory overwrite fixed: now works
203 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
204 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
205 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
206 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
207 | 5 | Sound | medlib | keep | crash, hang or memory overwrite fixed: now works
208 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
209 | 5 | Sound | medlib | keep | crash, hang or memory overwrite fixed: now works
211 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
216 | 5 | Gadgets & menus | menuslib | keep | crash, hang or memory overwrite fixed: now works
217 | 5 | Gadgets & menus | menuslib | keep | wrong or missing visible result fixed: now works
218 | 5 | Gadgets & menus | menuslib | keep | wrong or missing visible result fixed: now works
219 | 5 | Gadgets & menus | menuslib | keep | wrong or missing visible result fixed: now works
220 | 5 | Gadgets & menus | menuslib | keep | crash, hang or memory overwrite fixed: now works
223 | 5 | Input | mouselib | keep | wrong or missing visible result fixed: now works
224 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
225 | 5 | Graphics | palettelib | keep | crash, hang or memory overwrite fixed: now works
226 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
227 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
228 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
229 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
233 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
234 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
235 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
236 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
237 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
238 | 5 | Numbers & dates | printlib | keep | wrong or missing visible result fixed: now works
241 | 5 | Numbers & dates | printlib | keep | crash, hang or memory overwrite fixed: now works
242 | 5 | Strings | printlib | keep | wrong or missing visible result fixed: now works
245 | 5 | Input | rawkeylib | keep | wrong or missing visible result fixed: now works
246 | 5 | System | rundebuglib | keep | wrong or missing visible result fixed: now works
247 | 5 | Windows & screens | screenslib | keep | crash, hang or memory overwrite fixed: now works
248 | 5 | Windows & screens | screenslib | keep | wrong or missing visible result fixed: now works
249 | 5 | Windows & screens | screenslib | keep | crash, hang or memory overwrite fixed: now works
250 | 5 | Windows & screens | screenslib | keep | wrong or missing visible result fixed: now works
251 | 5 | System | screenslib | keep | crash, hang or memory overwrite fixed: now works
252 | 5 | System | seriallib | keep | wrong or missing visible result fixed: now works
253 | 5 | System | seriallib | keep | crash, hang or memory overwrite fixed: now works
256 | 5 | System | seriallib | keep | crash, hang or memory overwrite fixed: now works
258 | 5 | System | seriallib | keep | crash, hang or memory overwrite fixed: now works
260 | 5 | System | seriallib | keep | wrong or missing visible result fixed: now works
265 | 5 | Graphics | shapeslib | keep | crash, hang or memory overwrite fixed: now works
266 | 5 | Graphics | shapeslib | keep | wrong or missing visible result fixed: now works
270 | 5 | System | shapeslib | keep | crash, hang or memory overwrite fixed: now works
271 | 5 | Graphics | shapetrixlib | keep | wrong or missing visible result fixed: now works
273 | 5 | Graphics | shapetrixlib | keep | crash, hang or memory overwrite fixed: now works
274 | 5 | Graphics | shapetrixlib | keep | wrong or missing visible result fixed: now works
275 | 5 | Data structures | sortlib | keep | crash, hang or memory overwrite fixed: now works
276 | 5 | Data structures | sortlib | keep | wrong or missing visible result fixed: now works
279 | 5 | Sound | speaklib | keep | wrong or missing visible result fixed: now works
280 | 5 | Graphics | spriteslib | keep | wrong or missing visible result fixed: now works
282 | 5 | Graphics | spriteslib | keep | wrong or missing visible result fixed: now works
283 | 5 | Graphics | spriteslib | keep | wrong or missing visible result fixed: now works
284 | 5 | Graphics | stencillib | keep | wrong or missing visible result fixed: now works
285 | 5 | Strings | stringfunclib | keep | wrong or missing visible result fixed: now works
286 | 5 | Strings | stringfunclib | keep | wrong or missing visible result fixed: now works
289 | 5 | Sound | trackerlib | keep | crash, hang or memory overwrite fixed: now works
290 | 5 | Sound | trackerlib | keep | wrong or missing visible result fixed: now works
291 | 5 | Sound | trackerlib | keep | wrong or missing visible result fixed: now works
293 | 5 | Sound | trackerlib | keep | wrong or missing visible result fixed: now works
294 | 5 | Sound | trackerlib | keep | wrong or missing visible result fixed: now works
295 | 5 | Sound | trackerlib | keep | crash, hang or memory overwrite fixed: now works
297 | 5 | System | utillib | keep | wrong or missing visible result fixed: now works
299 | 5 | System | utillib | keep | wrong or missing visible result fixed: now works
301 | 5 | Numbers & dates | vallib | keep | wrong or missing visible result fixed: now works
302 | 5 | Numbers & dates | vallib | keep | crash, hang or memory overwrite fixed: now works
303 | 5 | Numbers & dates | vallib | keep | wrong or missing visible result fixed: now works
304 | 5 | Numbers & dates | vallib | keep | wrong or missing visible result fixed: now works
307 | 5 | System | wbstartuplib | keep | wrong or missing visible result fixed: now works
308 | 5 | Input | wbstartuplib | keep | crash, hang or memory overwrite fixed: now works
310 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
311 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
312 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
313 | 5 | Input | windowslib | keep | wrong or missing visible result fixed: now works
314 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
315 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
316 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
317 | 5 | Windows & screens | windowslib | keep | crash, hang or memory overwrite fixed: now works
319 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
321 | 5 | Input | windowslib | keep | wrong or missing visible result fixed: now works
322 | 5 | Windows & screens | windowslib | keep | wrong or missing visible result fixed: now works
327 | 5 | Gadgets & menus | gtlib | keep | crash, hang or memory overwrite fixed: now works
328 | 5 | Gadgets & menus | gtlib | keep | crash, hang or memory overwrite fixed: now works
334 | 5 | Sound | medlib | keep | wrong or missing visible result fixed: now works
335 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
341 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
342 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
343 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
344 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
345 | 5 | Files | freqlib | keep | wrong or missing visible result fixed: now works
390 | 5 | Graphics | 2dlib | keep | wrong or missing visible result fixed: now works
392 | 5 | Graphics | 2dlib | keep | crash, hang or memory overwrite fixed: now works
397 | 5 | Graphics | animlib | keep | crash, hang or memory overwrite fixed: now works
398 | 5 | System | animlib | keep | crash, hang or memory overwrite fixed: now works
399 | 5 | Graphics | animlib | keep | crash, hang or memory overwrite fixed: now works
400 | 5 | Graphics | animlib | keep | crash, hang or memory overwrite fixed: now works
401 | 5 | Graphics | animlib | keep | crash, hang or memory overwrite fixed: now works
402 | 5 | Graphics | animlib | keep | wrong or missing visible result fixed: now works
403 | 5 | Files | asllib | keep | wrong or missing visible result fixed: now works
404 | 5 | Graphics | blitzcoplib | keep | wrong or missing visible result fixed: now works
405 | 5 | Graphics | blitzcoplib | keep | crash, hang or memory overwrite fixed: now works
406 | 5 | Graphics | blitzcoplib | keep | crash, hang or memory overwrite fixed: now works
407 | 5 | Graphics | blitzcoplib | keep | crash, hang or memory overwrite fixed: now works
411 | 5 | Graphics | displaylib | keep | wrong or missing visible result fixed: now works
412 | 5 | System | displaylib | keep | crash, hang or memory overwrite fixed: now works
413 | 5 | Graphics | displaylib | keep | wrong or missing visible result fixed: now works
415 | 5 | Input | gameiolib | keep | crash, hang or memory overwrite fixed: now works
420 | 5 | Graphics | polylib | keep | crash, hang or memory overwrite fixed: now works
424 | 5 | Strings | stringfunclib | keep | wrong or missing visible result fixed: now works
427 | 5 | Graphics | bb_blitlib | keep | wrong or missing visible result fixed: now works
430 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
432 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
434 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
437 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
439 | 5 | Sound | ciatrklib | keep | crash, hang or memory overwrite fixed: now works
442 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
443 | 5 | Sound | ciatrklib | keep | crash, hang or memory overwrite fixed: now works
448 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
449 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
451 | 5 | Sound | ciatrklib | keep | wrong or missing visible result fixed: now works
453 | 5 | Sound | ciatrklib | keep | crash, hang or memory overwrite fixed: now works
461 | 5 | Strings | neilsreqtoolslib | keep | wrong or missing visible result fixed: now works
462 | 5 | Files | neilsreqtoolslib | keep | wrong or missing visible result fixed: now works
463 | 5 | System | neilsreqtoolslib | keep | crash, hang or memory overwrite fixed: now works
464 | 5 | Windows & screens | neilsreqtoolslib | keep | wrong or missing visible result fixed: now works
465 | 5 | Strings | neilsreqtoolslib | keep | crash, hang or memory overwrite fixed: now works
466 | 5 | Windows & screens | neilsreqtoolslib | keep | crash, hang or memory overwrite fixed: now works
468 | 5 | Gadgets & menus | popupwinlib | keep | crash, hang or memory overwrite fixed: now works
469 | 5 | Gadgets & menus | popupwinlib | keep | wrong or missing visible result fixed: now works
470 | 5 | Gadgets & menus | popupwinlib | keep | crash, hang or memory overwrite fixed: now works
471 | 5 | Gadgets & menus | popupwinlib | keep | wrong or missing visible result fixed: now works
476 | 5 | Sound | ciatrklib, ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
477 | 5 | Sound | ciatrklib, ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
480 | 5 | Sound | ciatrklib, ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
481 | 5 | Sound | ciatrklib, ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
484 | 5 | Data structures | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
486 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
487 | 5 | Files | riamosfunclib | keep | wrong or missing visible result fixed: now works
488 | 5 | Files | riamosfunclib | keep | wrong or missing visible result fixed: now works
489 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
490 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
491 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
492 | 5 | Data structures | riamosfunclib | keep | wrong or missing visible result fixed: now works
493 | 5 | Strings | riamosfunclib | keep | wrong or missing visible result fixed: now works
494 | 5 | Files | riamosfunclib | keep | wrong or missing visible result fixed: now works
496 | 5 | Files | riamosfunclib | keep | wrong or missing visible result fixed: now works
497 | 5 | Data structures | riamosfunclib | keep | wrong or missing visible result fixed: now works
498 | 5 | Data structures | riamosfunclib | keep | wrong or missing visible result fixed: now works
500 | 5 | Data structures | riamosfunclib | keep | wrong or missing visible result fixed: now works
501 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
502 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
503 | 5 | Files | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
504 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
505 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
506 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
507 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
509 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
510 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
511 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
512 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
513 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
515 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
516 | 5 | System | riapplib | keep | crash, hang or memory overwrite fixed: now works
517 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
519 | 5 | Strings | riapplib | keep | wrong or missing visible result fixed: now works
520 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
521 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
522 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
523 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
524 | 5 | System | riapplib | keep | crash, hang or memory overwrite fixed: now works
525 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
527 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
528 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
529 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
531 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
532 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
534 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
535 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
536 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
537 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
538 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
539 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
540 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
541 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
542 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
544 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
545 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
547 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
548 | 5 | Graphics | ribbmaplib | keep | wrong or missing visible result fixed: now works
549 | 5 | Graphics | ribbmaplib | keep | crash, hang or memory overwrite fixed: now works
550 | 5 | Graphics | ribbmaplib | keep | wrong or missing visible result fixed: now works
551 | 5 | Files | ribbmaplib | keep | crash, hang or memory overwrite fixed: now works
552 | 5 | Files | ribbmaplib | keep | crash, hang or memory overwrite fixed: now works
553 | 5 | Files | ribbmaplib | keep | crash, hang or memory overwrite fixed: now works
554 | 5 | Files | ribbmaplib | keep | wrong or missing visible result fixed: now works
555 | 5 | Input | ricommoditieslib | keep | crash, hang or memory overwrite fixed: now works
556 | 5 | System | ricommoditieslib | keep | wrong or missing visible result fixed: now works
559 | 5 | System | ricommoditieslib | keep | crash, hang or memory overwrite fixed: now works
562 | 5 | System | ricommoditieslib | keep | wrong or missing visible result fixed: now works
563 | 5 | System | ricommoditieslib | keep | wrong or missing visible result fixed: now works
565 | 5 | Input | ricommoditieslib | keep | wrong or missing visible result fixed: now works
566 | 5 | Input | ricommoditieslib | keep | wrong or missing visible result fixed: now works
570 | 5 | Sound | ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
571 | 5 | Sound | ritrackerlib | keep | crash, hang or memory overwrite fixed: now works
574 | 5 | Sound | ricompactdisclib | keep | crash, hang or memory overwrite fixed: now works
575 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
576 | 5 | Sound | ricompactdisclib | keep | crash, hang or memory overwrite fixed: now works
579 | 5 | Sound | ricompactdisclib | keep | crash, hang or memory overwrite fixed: now works
580 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
581 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
582 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
585 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
587 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
591 | 5 | Graphics | ricopperfxlib | keep | wrong or missing visible result fixed: now works
594 | 5 | Graphics | ricopperfxlib | keep | crash, hang or memory overwrite fixed: now works
595 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
596 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
597 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
598 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
599 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
601 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
603 | 5 | Graphics | ridatatypeslib | keep | crash, hang or memory overwrite fixed: now works
604 | 5 | Files | ridatatypeslib | keep | crash, hang or memory overwrite fixed: now works
605 | 5 | Files | ridatatypeslib | keep | wrong or missing visible result fixed: now works
606 | 5 | Graphics | ridatatypeslib | keep | crash, hang or memory overwrite fixed: now works
607 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
610 | 5 | System | ridebuglib | keep | wrong or missing visible result fixed: now works
612 | 5 | System | ridebuglib | keep | crash, hang or memory overwrite fixed: now works
613 | 5 | System | ridebuglib | keep | crash, hang or memory overwrite fixed: now works
614 | 5 | System | ridisasmlib | keep | wrong or missing visible result fixed: now works
615 | 5 | System | ridisasmlib | keep | wrong or missing visible result fixed: now works
617 | 5 | System | ridisasmlib | keep | crash, hang or memory overwrite fixed: now works
618 | 5 | Strings | ridoslib | keep | wrong or missing visible result fixed: now works
620 | 5 | Files | ridoslib | keep | wrong or missing visible result fixed: now works
622 | 5 | Files | ridoslib | keep | wrong or missing visible result fixed: now works
623 | 5 | System | ridoslib | keep | wrong or missing visible result fixed: now works
624 | 5 | Files | ridoslib | keep | wrong or missing visible result fixed: now works
625 | 5 | Files | ridoslib | keep | wrong or missing visible result fixed: now works
627 | 5 | Files | ridoslib | keep | crash, hang or memory overwrite fixed: now works
628 | 5 | Files | ridoslib | keep | wrong or missing visible result fixed: now works
629 | 5 | Data structures | riencryptlib | keep | crash, hang or memory overwrite fixed: now works
630 | 5 | Data structures | riencryptlib | keep | crash, hang or memory overwrite fixed: now works
631 | 5 | Numbers & dates | rievallib | keep | crash, hang or memory overwrite fixed: now works
632 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
633 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
634 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
635 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
636 | 5 | Numbers & dates | rievallib | keep | crash, hang or memory overwrite fixed: now works
637 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
638 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
639 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
640 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
641 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
642 | 5 | Numbers & dates | rievallib | keep | crash, hang or memory overwrite fixed: now works
643 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
644 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
645 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
646 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
647 | 5 | System | rifastseriallib | keep | crash, hang or memory overwrite fixed: now works
648 | 5 | System | rifastseriallib | keep | crash, hang or memory overwrite fixed: now works
651 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
652 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
653 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
654 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
656 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
659 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
660 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
663 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
665 | 5 | Graphics | rifnslib | keep | crash, hang or memory overwrite fixed: now works
667 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
670 | 5 | Graphics | rifxlib | keep | crash, hang or memory overwrite fixed: now works
671 | 5 | Graphics | rifxlib | keep | crash, hang or memory overwrite fixed: now works
675 | 5 | Graphics | rifxlib | keep | wrong or missing visible result fixed: now works
678 | 5 | Graphics | rigfxlib | keep | wrong or missing visible result fixed: now works
680 | 5 | Graphics | rigfxlib | keep | crash, hang or memory overwrite fixed: now works
681 | 5 | Graphics | rigfxlib | keep | wrong or missing visible result fixed: now works
682 | 5 | Graphics | rigfxlib | keep | wrong or missing visible result fixed: now works
687 | 5 | Files | rigfxlib | keep | crash, hang or memory overwrite fixed: now works
688 | 5 | Files | rigfxlib | keep | crash, hang or memory overwrite fixed: now works
689 | 5 | Gadgets & menus | rigtmenulib | keep | wrong or missing visible result fixed: now works
691 | 5 | Gadgets & menus | rigtmenulib | keep | wrong or missing visible result fixed: now works
692 | 5 | Gadgets & menus | rigtmenulib | keep | wrong or missing visible result fixed: now works
694 | 5 | Gadgets & menus | rigtmenulib | keep | wrong or missing visible result fixed: now works
696 | 5 | Graphics | riintuilib | keep | crash, hang or memory overwrite fixed: now works
697 | 5 | Graphics | riintuilib | keep | wrong or missing visible result fixed: now works
698 | 5 | Graphics | riintuilib | keep | crash, hang or memory overwrite fixed: now works
699 | 5 | Graphics | riintuilib | keep | wrong or missing visible result fixed: now works
701 | 5 | System | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
702 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
703 | 5 | Strings | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
708 | 5 | Graphics | rilesdebuglib | keep | wrong or missing visible result fixed: now works
709 | 5 | Graphics | rilesdebuglib | keep | wrong or missing visible result fixed: now works
710 | 5 | Graphics | rilesdebuglib | keep | wrong or missing visible result fixed: now works
711 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
712 | 5 | Strings | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
714 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
716 | 5 | Strings | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
717 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
718 | 5 | Strings | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
719 | 5 | Strings | rilesdebuglib | keep | wrong or missing visible result fixed: now works
720 | 5 | Strings | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
721 | 5 | System | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
722 | 5 | System | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
723 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
724 | 5 | Data structures | rilinkedlistlib | keep | crash, hang or memory overwrite fixed: now works
725 | 5 | Data structures | rilinkedlistlib | keep | wrong or missing visible result fixed: now works
726 | 5 | Data structures | rilinkedlistlib | keep | wrong or missing visible result fixed: now works
727 | 5 | Data structures | rilinkedlistlib | keep | crash, hang or memory overwrite fixed: now works
728 | 5 | Data structures | rilinkedlistlib | keep | wrong or missing visible result fixed: now works
729 | 5 | Data structures | rilinkedlistlib | keep | wrong or missing visible result fixed: now works
730 | 5 | Data structures | rilinkedlistlib | keep | crash, hang or memory overwrite fixed: now works
733 | 5 | Data structures | rilinkedlistlib | keep | crash, hang or memory overwrite fixed: now works
735 | 5 | Data structures | rilinkedlistlib | keep | wrong or missing visible result fixed: now works
737 | 5 | Gadgets & menus | rilvcallhooklib | keep | wrong or missing visible result fixed: now works
738 | 5 | Gadgets & menus | rilvcallhooklib | keep | wrong or missing visible result fixed: now works
739 | 5 | Gadgets & menus | rilvcallhooklib | keep | crash, hang or memory overwrite fixed: now works
740 | 5 | Gadgets & menus | rilvcallhooklib | keep | wrong or missing visible result fixed: now works
742 | 5 | Gadgets & menus | rilvcallhooklib | keep | wrong or missing visible result fixed: now works
743 | 5 | Strings | rimisclib | keep | wrong or missing visible result fixed: now works
744 | 5 | Input | rimisclib | keep | crash, hang or memory overwrite fixed: now works
745 | 5 | System | rimisclib | keep | crash, hang or memory overwrite fixed: now works
747 | 5 | Windows & screens | rimisclib | keep | wrong or missing visible result fixed: now works
749 | 5 | Windows & screens | rimisclib | keep | wrong or missing visible result fixed: now works
750 | 5 | Windows & screens | rimisclib | keep | wrong or missing visible result fixed: now works
751 | 5 | Strings | rimisclib | keep | crash, hang or memory overwrite fixed: now works
752 | 5 | Input | rimisclib | keep | crash, hang or memory overwrite fixed: now works
754 | 5 | Strings | rimisclib | keep | crash, hang or memory overwrite fixed: now works
755 | 5 | Input | rimisclib | keep | wrong or missing visible result fixed: now works
758 | 5 | Files | rimisclib | keep | wrong or missing visible result fixed: now works
759 | 5 | Windows & screens | rimisclib | keep | wrong or missing visible result fixed: now works
760 | 5 | Windows & screens | rimisclib | keep | crash, hang or memory overwrite fixed: now works
761 | 5 | Windows & screens | rimisclib | keep | crash, hang or memory overwrite fixed: now works
762 | 5 | Windows & screens | rimisclib | keep | crash, hang or memory overwrite fixed: now works
764 | 5 | System | rinonvolatilelib | keep | wrong or missing visible result fixed: now works
766 | 5 | Graphics | ripacklib | keep | crash, hang or memory overwrite fixed: now works
767 | 5 | Files | ripacklib | keep | crash, hang or memory overwrite fixed: now works
772 | 5 | Files | ripacklib | keep | wrong or missing visible result fixed: now works
773 | 5 | Graphics | ripacklib | keep | wrong or missing visible result fixed: now works
774 | 5 | Graphics | ripacklib | keep | wrong or missing visible result fixed: now works
776 | 5 | Graphics | ripacklib | keep | crash, hang or memory overwrite fixed: now works
777 | 5 | Graphics | ripacklib | keep | crash, hang or memory overwrite fixed: now works
778 | 5 | Files | ripacklib | keep | crash, hang or memory overwrite fixed: now works
779 | 5 | System | riregistrylib | keep | wrong or missing visible result fixed: now works
780 | 5 | System | riregistrylib | keep | crash, hang or memory overwrite fixed: now works
781 | 5 | System | riregistrylib | keep | crash, hang or memory overwrite fixed: now works
782 | 5 | System | riregistrylib | keep | wrong or missing visible result fixed: now works
783 | 5 | Strings | riregistrylib | keep | wrong or missing visible result fixed: now works
784 | 5 | Strings | rireqlib | keep | wrong or missing visible result fixed: now works
785 | 5 | Files | rireqlib | keep | wrong or missing visible result fixed: now works
786 | 5 | Windows & screens | rireqlib | keep | wrong or missing visible result fixed: now works
788 | 5 | Files | rireqlib | keep | crash, hang or memory overwrite fixed: now works
789 | 5 | Files | rireqlib | keep | wrong or missing visible result fixed: now works
790 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
793 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
794 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
795 | 5 | Strings | riseriallib | keep | wrong or missing visible result fixed: now works
796 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
797 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
799 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
800 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
801 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
803 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
804 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
805 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
807 | 5 | Graphics | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
808 | 5 | Graphics | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
809 | 5 | Graphics | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
811 | 5 | Graphics | rishapeslib | keep | wrong or missing visible result fixed: now works
814 | 5 | Files | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
815 | 5 | Files | rishapeslib | keep | wrong or missing visible result fixed: now works
816 | 5 | Files | rishapeslib | keep | wrong or missing visible result fixed: now works
817 | 5 | Files | rishapeslib | keep | wrong or missing visible result fixed: now works
820 | 5 | Graphics | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
823 | 5 | Files | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
824 | 5 | Data structures | risortlib | keep | crash, hang or memory overwrite fixed: now works
825 | 5 | Data structures | risortlib | keep | crash, hang or memory overwrite fixed: now works
826 | 5 | Data structures | risortlib | keep | wrong or missing visible result fixed: now works
827 | 5 | Data structures | risortlib | keep | crash, hang or memory overwrite fixed: now works
828 | 5 | Sound | risoundlib, risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
829 | 5 | Sound | risoundlib, risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
830 | 5 | Sound | risoundlib, risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
831 | 5 | Sound | risoundlib, risoundlib2 | keep | wrong or missing visible result fixed: now works
832 | 5 | Sound | risoundlib, risoundlib2 | keep | wrong or missing visible result fixed: now works
833 | 5 | Files | ristcdecrunchlib, ristonecrackerlib | keep | crash, hang or memory overwrite fixed: now works
836 | 5 | Files | ristonecrackerlib | keep | crash, hang or memory overwrite fixed: now works
837 | 5 | System | rithreadlib | keep | wrong or missing visible result fixed: now works
838 | 5 | System | rithreadlib | keep | wrong or missing visible result fixed: now works
839 | 5 | System | rithreadlib | keep | wrong or missing visible result fixed: now works
840 | 5 | Files | ritooltypeslib | keep | wrong or missing visible result fixed: now works
841 | 5 | Files | ritooltypeslib | keep | crash, hang or memory overwrite fixed: now works
842 | 5 | Files | ritooltypeslib | keep | crash, hang or memory overwrite fixed: now works
843 | 5 | Files | ritooltypeslib | keep | wrong or missing visible result fixed: now works
844 | 5 | Files | ritooltypeslib | keep | wrong or missing visible result fixed: now works
847 | 5 | Graphics | ritooltypeslib | keep | crash, hang or memory overwrite fixed: now works
852 | 5 | Files | ritooltypeslib | keep | wrong or missing visible result fixed: now works
854 | 5 | Graphics | ritooltypeslib | keep | wrong or missing visible result fixed: now works
855 | 5 | Files | ritooltypeslib | keep | crash, hang or memory overwrite fixed: now works
856 | 5 | System | ritrackdisklib | keep | wrong or missing visible result fixed: now works
858 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
860 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
861 | 5 | System | ritrackdisklib | keep | wrong or missing visible result fixed: now works
862 | 5 | System | ritrackdisklib | keep | wrong or missing visible result fixed: now works
863 | 5 | System | ritrackdisklib | keep | wrong or missing visible result fixed: now works
864 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
865 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
868 | 5 | System | rizonejoylib | keep | wrong or missing visible result fixed: now works
870 | 5 | Input | rizonejoylib | keep | crash, hang or memory overwrite fixed: now works
871 | 5 | System | rizonejoylib | keep | wrong or missing visible result fixed: now works
872 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
873 | 5 | Input | rizonejoylib | keep | crash, hang or memory overwrite fixed: now works
878 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
879 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
881 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
882 | 5 | Data structures | riarrayslib | keep | crash, hang or memory overwrite fixed: now works
883 | 5 | Graphics | richunkylib | keep | crash, hang or memory overwrite fixed: now works
884 | 5 | Graphics | richunkylib | keep | crash, hang or memory overwrite fixed: now works
886 | 5 | Graphics | richunkylib | keep | wrong or missing visible result fixed: now works
889 | 5 | Graphics | ridisplaylib | keep | crash, hang or memory overwrite fixed: now works
890 | 5 | Graphics | ridisplaylib | keep | wrong or missing visible result fixed: now works
892 | 5 | Graphics | rimapeditorlib | keep | crash, hang or memory overwrite fixed: now works
897 | 5 | Strings | rimapeditorlib | keep | crash, hang or memory overwrite fixed: now works
898 | 5 | Graphics | rimapeditorlib | keep | wrong or missing visible result fixed: now works
899 | 5 | Strings | rimapeditorlib | keep | wrong or missing visible result fixed: now works
901 | 5 | Graphics | rimapshapeslib | keep | crash, hang or memory overwrite fixed: now works
902 | 5 | Graphics | rimapshapeslib | keep | wrong or missing visible result fixed: now works
908 | 5 | Graphics | risnowlib | keep | crash, hang or memory overwrite fixed: now works
909 | 5 | Graphics | risnowlib | keep | crash, hang or memory overwrite fixed: now works
910 | 5 | Graphics | risnowlib | keep | wrong or missing visible result fixed: now works
912 | 5 | Graphics | risnowlib | keep | crash, hang or memory overwrite fixed: now works
914 | 5 | Graphics | risnowlib | keep | wrong or missing visible result fixed: now works
924 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
926 | 5 | Sound | risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
927 | 5 | Sound | risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
928 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
929 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
931 | 5 | Sound | risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
932 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
933 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
934 | 5 | Sound | risoundlib2 | keep | wrong or missing visible result fixed: now works
937 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
939 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
941 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
942 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
943 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
945 | 5 | Sound | risoundlib, risoundlib2 | keep | wrong or missing visible result fixed: now works
948 | 5 | Sound | ricompactdisclib | keep | crash, hang or memory overwrite fixed: now works
949 | 5 | Graphics | displaylib | keep | wrong or missing visible result fixed: now works
952 | 5 | Gadgets & menus | gadgetslib | keep | wrong or missing visible result fixed: now works
953 | 5 | System | shapeslib | keep | crash, hang or memory overwrite fixed: now works
954 | 5 | System | spriteslib | keep | crash, hang or memory overwrite fixed: now works
955 | 5 | System | fontlib | keep | crash, hang or memory overwrite fixed: now works
956 | 5 | System | memlib | keep | crash, hang or memory overwrite fixed: now works
957 | 5 | System | trackerlib | keep | crash, hang or memory overwrite fixed: now works
958 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
959 | 5 | System | execlib | keep | wrong or missing visible result fixed: now works
960 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
962 | 5 | Gadgets & menus | gtlib | keep | wrong or missing visible result fixed: now works
965 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
966 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
968 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
971 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
972 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
977 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
979 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
981 | 5 | Gadgets & menus | menuslib | keep | wrong or missing visible result fixed: now works
983 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
986 | 5 | Graphics | 2dlib | keep | wrong or missing visible result fixed: now works
987 | 5 | Graphics | polylib | keep | crash, hang or memory overwrite fixed: now works
989 | 5 | Gadgets & menus | blitzoslib | keep | wrong or missing visible result fixed: now works
990 | 5 | Gadgets & menus | gtlib | keep | wrong or missing visible result fixed: now works
991 | 5 | Graphics | ripacklib | keep | crash, hang or memory overwrite fixed: now works
995 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
998 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
999 | 5 | Graphics | shapeslib, spriteslib | keep | wrong or missing visible result fixed: now works
1000 | 5 | Graphics | 2dlib | keep | wrong or missing visible result fixed: now works
1001 | 5 | Numbers & dates | datelib | keep | wrong or missing visible result fixed: now works
1002 | 5 | Graphics | palettelib | keep | wrong or missing visible result fixed: now works
1003 | 5 | Numbers & dates | vallib | keep | wrong or missing visible result fixed: now works
1004 | 5 | Graphics | shapetrixlib | keep | wrong or missing visible result fixed: now works
1026 | 5 | Files | fileiolib | keep | crash, hang or memory overwrite fixed: now works
1027 | 5 | Strings | rimisclib | keep | crash, hang or memory overwrite fixed: now works
1028 | 5 | Strings | riwbspritelib | keep | crash, hang or memory overwrite fixed: now works
1029 | 5 | Numbers & dates | datelib | keep | crash, hang or memory overwrite fixed: now works
1030 | 5 | Strings | stringfunclib | keep | crash, hang or memory overwrite fixed: now works
1032 | 5 | Input | inputoutputlib | keep | wrong or missing visible result fixed: now works
1033 | 5 | Graphics | 2dlib, polylib | keep | crash, hang or memory overwrite fixed: now works
1035 | 5 | Graphics | polylib | keep | crash, hang or memory overwrite fixed: now works
1040 | 5 | Graphics | bitmaplib | keep | wrong or missing visible result fixed: now works
1042 | 5 | Files | freqlib | keep | crash, hang or memory overwrite fixed: now works
1045 | 5 | Graphics | bblitlib | keep | crash, hang or memory overwrite fixed: now works
1049 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1051 | 5 | Graphics | displaylib | keep | crash, hang or memory overwrite fixed: now works
1052 | 5 | Graphics | shapeslib | keep | crash, hang or memory overwrite fixed: now works
1054 | 5 | Graphics | shapeslib | keep | crash, hang or memory overwrite fixed: now works
1060 | 5 | System | utillib | keep | crash, hang or memory overwrite fixed: now works
1061 | 5 | Sound | medlib | keep | crash, hang or memory overwrite fixed: now works
1063 | 5 | Data structures | staticslib | keep | crash, hang or memory overwrite fixed: now works
1064 | 5 | Numbers & dates | vallib | keep | wrong or missing visible result fixed: now works
1066 | 5 | Sound | medlib | keep | crash, hang or memory overwrite fixed: now works
1070 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1073 | 5 | System | rundebuglib | keep | crash, hang or memory overwrite fixed: now works
1074 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1081 | 5 | System | ridoslib | keep | crash, hang or memory overwrite fixed: now works
1083 | 5 | Graphics | ritooltypeslib | keep | wrong or missing visible result fixed: now works
1086 | 5 | System | rithreadlib | keep | crash, hang or memory overwrite fixed: now works
1087 | 5 | Numbers & dates | rievallib | keep | wrong or missing visible result fixed: now works
1088 | 5 | Files | rireqlib | keep | crash, hang or memory overwrite fixed: now works
1090 | 5 | Files | rireqlib | keep | wrong or missing visible result fixed: now works
1091 | 5 | Windows & screens | rireqlib | keep | wrong or missing visible result fixed: now works
1094 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
1096 | 5 | System | riarexxlib | keep | wrong or missing visible result fixed: now works
1098 | 5 | Graphics | ridatatypeslib | keep | wrong or missing visible result fixed: now works
1099 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
1100 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
1101 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
1103 | 5 | System | riapplib | keep | wrong or missing visible result fixed: now works
1105 | 5 | Graphics | ripacklib | keep | crash, hang or memory overwrite fixed: now works
1106 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
1107 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
1108 | 5 | Files | ribbmaplib | keep | wrong or missing visible result fixed: now works
1109 | 5 | Graphics | rishapeslib | keep | wrong or missing visible result fixed: now works
1112 | 5 | Graphics | ripacklib | keep | wrong or missing visible result fixed: now works
1113 | 5 | Graphics | ribbmaplib | keep | crash, hang or memory overwrite fixed: now works
1115 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
1116 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
1117 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
1118 | 5 | Graphics | rishapeslib | keep | crash, hang or memory overwrite fixed: now works
1119 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
1120 | 5 | Graphics | rianimlib | keep | wrong or missing visible result fixed: now works
1121 | 5 | Graphics | rianimlib | keep | crash, hang or memory overwrite fixed: now works
1124 | 5 | System | rifnslib | keep | wrong or missing visible result fixed: now works
1125 | 5 | Graphics | rigfxlib | keep | wrong or missing visible result fixed: now works
1126 | 5 | Graphics | ricopperfxlib | keep | crash, hang or memory overwrite fixed: now works
1127 | 5 | Graphics | rifxlib | keep | wrong or missing visible result fixed: now works
1130 | 5 | Graphics | rifnslib | keep | wrong or missing visible result fixed: now works
1132 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
1133 | 5 | System | rimapeditorlib | keep | wrong or missing visible result fixed: now works
1134 | 5 | Graphics | rimapshapeslib | keep | wrong or missing visible result fixed: now works
1135 | 5 | System | risnowlib | keep | wrong or missing visible result fixed: now works
1136 | 5 | Input | rizonejoylib | keep | wrong or missing visible result fixed: now works
1138 | 5 | System | ricompactdisclib | keep | crash, hang or memory overwrite fixed: now works
1139 | 5 | System | risoundlib2 | keep | crash, hang or memory overwrite fixed: now works
1140 | 5 | Gadgets & menus | popupwinlib | keep | crash, hang or memory overwrite fixed: now works
1141 | 5 | Graphics | rimapshapeslib | keep | crash, hang or memory overwrite fixed: now works
1142 | 5 | Files | ridoslib | keep | crash, hang or memory overwrite fixed: now works
1143 | 5 | System | riapplib | keep | crash, hang or memory overwrite fixed: now works
1144 | 5 | System | riarexxlib | keep | crash, hang or memory overwrite fixed: now works
1145 | 5 | System | riamosfunclib | keep | crash, hang or memory overwrite fixed: now works
1146 | 5 | Sound | ciatrklib | keep | crash, hang or memory overwrite fixed: now works
1147 | 5 | Files | ristonecrackerlib | keep | crash, hang or memory overwrite fixed: now works
1148 | 5 | System | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
1149 | 5 | Files | ritooltypeslib | keep | crash, hang or memory overwrite fixed: now works
1150 | 5 | Windows & screens | rimisclib | keep | crash, hang or memory overwrite fixed: now works
1151 | 5 | Graphics | riwbspritelib | keep | crash, hang or memory overwrite fixed: now works
1154 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
1156 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
1157 | 5 | Sound | ricompactdisclib | keep | wrong or missing visible result fixed: now works
1159 | 5 | System | rifastseriallib | keep | wrong or missing visible result fixed: now works
1160 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
1161 | 5 | System | riseriallib | keep | crash, hang or memory overwrite fixed: now works
1162 | 5 | System | riseriallib | keep | wrong or missing visible result fixed: now works
1163 | 5 | System | ritrackdisklib | keep | crash, hang or memory overwrite fixed: now works
1164 | 5 | System | rifastseriallib | keep | crash, hang or memory overwrite fixed: now works
1165 | 5 | Sound | ciatrklib | keep | crash, hang or memory overwrite fixed: now works
1168 | 5 | System | rilesdebuglib | keep | crash, hang or memory overwrite fixed: now works
1169 | 5 | System | rilesdebuglib | keep | wrong or missing visible result fixed: now works
1170 | 5 | System | ridisasmlib | keep | wrong or missing visible result fixed: now works
1190 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1193 | 5 | Graphics | shapeslib | keep | crash, hang or memory overwrite fixed: now works
1206 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1207 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1208 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1211 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1212 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1213 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1214 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1218 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1219 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1237 | 5 | Numbers & dates | modlib | keep | crash, hang or memory overwrite fixed: now works
1239 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1240 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1250 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1272 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1292 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1354 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1356 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1357 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1361 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1362 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1363 | 5 | Compiler | Compiler | keep | crash, hang or memory overwrite fixed: now works
1366 | 5 | Compiler | Compiler | keep | wrong or missing visible result fixed: now works
1381 | 5 | Gadgets & menus | gadgetslib, windowslib | keep | wrong or missing visible result fixed: now works
```
