---
title: environlib
description: The bugs of Blitz Basic 2 in the command library environlib that
  the BB2 C port fixes.
sidebar:
  order: 20
---

::fixed-bugs-library

## The Workbench screen

### The Workbench on a graphics card, and `WBViewMode` as a long {#workbench-screen}

`WBWidth`, `WBHeight`, `WBDepth` and `WBViewMode` tell a program the size,
the depth and the display mode of the Workbench screen, mostly so that it
can place its windows or open a screen like it. The original asked AmigaOS
for these values in a way that only fits the Amiga's own display modes.
With the Workbench on a graphics card, AmigaOS answers with the values of
a native mode instead. The same happened with a Workbench larger than its
display or in a mode of another monitor than the default one.

`WBViewMode` had a second fault, on every Amiga. It returned a word with
the mode bits of the screen, not the display ID by which AmigaOS names a
mode from Kickstart 2.0 on. A graphics card's modes cannot be told apart
by that word, and `Screen` could not use it: on a PAL high resolution
Workbench of Kickstart 3.1, `Screen` with `WBViewMode` as its view mode did
not open.

**What happened**

```basic
NPrint WBWidth,"x",WBHeight,", ",WBDepth," bits"
NPrint Hex$(WBViewMode)
End
```

On a graphics card, with a Workbench of 1680 x 1050 pixels in 24 bit, the
original prints

```text
640x512, 8 bits
FFFFC004
```

**With the port**

```text
1680x1050, 24 bits
50971302
```

`WBWidth`, `WBHeight` and `WBDepth` are the values of the Workbench screen
itself. On a native Workbench of the default monitor that fits its display
they are the same as with the original.

`WBViewMode` is a long, and from Kickstart 2.0 on it is the display ID of
the Workbench. **This changes its value on a native Workbench too:** in PAL
high resolution it is $8000, where the original returned $C000. `Screen`
takes it as its view mode. Kickstart 1.3 has no display IDs; there
`WBViewMode` still holds the mode bits.

**What to change**

* **Keep `WBViewMode` in a long**, `v.l=WBViewMode`. A word variable gets
  only the low word, which loses the part that names the monitor or the
  graphics card. With [Overflow Checking](/docs/language/types/) on, the
  assignment to a word stops with "OverFlow Error" when the value is $8000
  or more, which it already is on a high resolution Workbench.
* **Do not compare `WBViewMode` with mode bits** such as $C000. A program
  that needs the bits reads them from the Workbench screen:

  ```basic
  sc.l=LockPubScreen_("Workbench")
  If sc Then m.w=Peek.w(sc+76) : UnlockPubScreen_ 0,sc
  ```

* **Limit `WBDepth` before you use it for a bitmap.** On a graphics card it
  can be 15 to 32, but a `BitMap` has at most 8 bitplanes:

  ```basic
  d.w=WBDepth : If d>8 Then d=8
  ```

Issue: [WBWidth, WBHeight, WBDepth and WBViewMode returned substitute values on a graphics card (#1419)](https://github.com/fubar-coder/bb2-c/issues/1419).

::fixed-bugs-library{part="elsewhere"}
