# volamos 0.25.0: FFP results differ from the ROM's

`ffp.c` prints raw FFP words of the `mathtrans` functions (`T` lines)
and of the `mathffp` functions over 24 FFP words, every ordered pair for
the binary ones (`F` lines `op D1 D0 = D0`).

    export PATH=/opt/m68k-amigaos-gcc-16.2-rc27/bin:$PATH
    m68k-amigaos-gcc -noixemul -m68000 -O1 -o ffp ffp.c
    volamos --no-config --volumes-dir sys ffp > volamos.txt
    # on Kickstart 3.1:  TEST:ffp >TEST:out.txt   (amiga_run --machine a1200)
    diff out.txt volamos.txt

The whole output has 2542 lines (about 100 KB) and is not checked in:
`trans-rom.txt` and `trans-volamos.txt` are its `T` lines,
`ffp-valid-diff.txt` the `F` lines that differ for valid operands (zero,
or the top bit set and a nonzero exponent field). The report is
`../volamos-math-bitexact.md`.
