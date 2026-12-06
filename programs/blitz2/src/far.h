/*
 * far.h - FAR_BSS: a zero-initialised global outside the a4 area.
 *
 * Built with -fbaserel, the program's data and bss are one hunk that a4
 * addresses with 16-bit offsets, at most 65,534 bytes (the linker refuses
 * more).  TED and the compiler are to share one such area (change
 * compiler-static-library, design D2), so the large zero-initialised
 * buffers (256 bytes or more) are __far: gcc puts them into .bssfar, the
 * linker into a HUNK_BSS of their own (LoadSeg clears it, also on
 * Kickstart 1.x), and the code addresses them with absolute addresses.
 * The declarations in the headers carry FAR_BSS as well: a use without
 * it would be an a4-relative access, which the linker refuses
 * ("dangerous relocation").  The build checks the sum of the a4 areas
 * (cmake/check-a4-area.cmake).
 *
 * Empty without -fbaserel and on the host (tests/host compiles
 * exprtree.c).  Only for objects without an initialiser: gcc puts an
 * initialised __far object into .bssfar as well, and the assembler
 * refuses it.
 */
#ifndef BLITZ2_FAR_H
#define BLITZ2_FAR_H

#ifdef __baserel__
#define FAR_BSS __far
#else
#define FAR_BSS
#endif

#endif
