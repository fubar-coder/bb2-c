# The icons of the work disk (task 2.7, Q3)

2026-12-13. The staging (`cmake/release/pack.cmake`) copies both icons
unchanged; `release_packages` (task 3.1) checks that the files on the
disk and in the archive are byte-identical to the sources.

| On the disk | Source | Kind (byte 0x30 of the DiskObject) | Default tool |
|---|---|---|---|
| `blitz2.info` (383 bytes) | `archive/sources/blitz2-1.95/obj.info` | 3, `WBTOOL` (the icon of the program `blitz2`) | none (a tool) |
| `ReadMe.info` (396 bytes) | `archive/sources/ted-1.1/README.info` | 4, `WBPROJECT` | `blitz2:blitz2` (the string at the end of the file, length 14 with its 0) |

## The default tool of ReadMe.info

The task asks whether the default tool names a viewer that Workbench 1.3
has. It names `blitz2:blitz2`, the release's own program, not a program
of Workbench 1.3 (such as `More`). Opened from the icon, Workbench starts
`blitz2:blitz2` with `ReadMe` as its project: the launcher hands the
Workbench message to `ted` unchanged (`programs/blitz2/launcher/launcher.c`),
and TED loads the project file of the message
(`programs/blitz2/src/progmain.c`, `sm_NumArgs >= 2`: `wa[1].wa_Name`),
so the ReadMe opens in TED. That needs the assign `Blitz2:`; without it
Workbench asks for the volume `blitz2`. The ReadMe can also be read
with `More` or any text viewer.

The staging keeps `ReadMe.info` (the spec's list of the work disk names
it, Q3 (b)): the default tool works on Workbench 1.3 once `Blitz2:` is
assigned, which the ReadMe and both installation scripts make the first
step. This is the implementer's reading of the task's condition ("names a
viewer on Workbench 1.3"); if the coordinator reads it as "a program of
Workbench 1.3", the alternative is to leave `ReadMe.info` out (the task's
fallback) or to ship it with another default tool, which would be a
changed icon (Q3 says unchanged). Not checked in the emulator by a test
(group 4 drives the CLI, not the Workbench).
