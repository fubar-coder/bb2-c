# Amiberry 8.6.0: a saved state whose guest never wakes up again (report)

Draft, not posted. To be posted at https://github.com/BlitterStudio/amiberry/issues
by the maintainer of this repository.

Title:

    Savestate: rarely, a state is saved in which a waiting Amiga program never wakes up

Body:

---

## Summary

Rarely, a state saved over IPC (`SAVESTATE`) is bad: whenever it is loaded,
the emulation runs (50 fps, interrupts are taken), but the Amiga program
that was waiting in `Delay()` or for a directory drive when the state was
saved never goes on. We have one such state file. It fails on every load,
in 8.6.0 and in 8.5.0, so the fault is in the saved state and not in
loading it.

## Environment

- Amiberry 8.6.0, Linux x86-64, 16 logical CPUs
- A1200: 68020/68882, `cpu_speed=max`, `cpu_compatible=true`,
  `cpu_threaded=false`, JIT (`cachesize=16384`, `comp_flushmode=hard`),
  8 MB chip, 128 MB Z3 fast, Kickstart 3.1 (40.68), Workbench 3.1 from a
  read-only hardfile, two directory drives
- no display: `SDL_VIDEO_DRIVER=offscreen`, `SDL_AUDIO_DRIVER=dummy`

## What we do

1. Boot Workbench. A small program then loops: `Lock()` of a file on a
   directory drive that does not exist yet, `Delay(2)`.
2. 0.5 s later, send `SAVESTATE <state> <config>` over the IPC socket.
3. End Amiberry, start it with `--config FILE -G --statefile <state>` and
   create the file.

Expected: the loop finds the file, usually within a second.

## The bad state

| loaded in | loads | the loop went on |
|---|---:|---:|
| 8.6.0 | 16 | 0 |
| 8.5.0 | 16 | 0 |

Three other states, loaded the same way, went on in 96 of 96 loads.
After loading the bad state, over IPC:

- `PC=00F81472 SR=2000`, always: exec's idle loop in Kickstart 40.68
- `INTENA=602C INTREQ=1040 DMACON=02D0`
- `GET_STATUS`: not paused; `DEBUG_STATUS`: not stopped; `GET_FPS`: 50
- `ExecBase->DispCount` goes up by about 16 in 1.5 s; with a good state by
  about 164

So the guest is idle and alive, but what the program waits for does not
come.

## Not known

- What the program waits for: the reply to a filesystem packet or the
  timer request of `Delay()`.
- How often it happens: of 174 sessions that were mostly one save and one
  load each, 4 did not go on after the load, but only one of the 4 state
  files is bad. The other three load fine; we do not know why the machine
  did not go on in those sessions.
- Whether 8.5.0 also saves such states.

The state holds the memory of a running Workbench, so we would rather not
attach it in public. We can send it privately or look at anything in it
that helps.

---

In bb2-c: `tools/lib/amiga_emulation` saves such a state again or boots cold
(`restore failed (no start)` in `snapshot.log`). The bad state and its
configuration are kept outside the repository, in
`~/.local/share/bb2-c-work/amiberry-savestate/`.

An earlier version of this draft blamed the CPU thread (4 of 712 restores
with it, 0 of 708 without). That was wrong: the failures caught here ran
with `cpu_threaded=false`.
