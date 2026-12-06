/*
 * tedtypes.h - basic types for the TED core (src/core).
 *
 * The core builds for AmigaOS (m68k-amigaos-gcc, exec types from the NDK)
 * and natively on the host (TED_HOST, set by CMake for the `host` preset).
 * It must not include any other AmigaOS header: everything the core needs
 * from the system goes through hooks.h.
 */
#ifndef TED_TEDTYPES_H
#define TED_TEDTYPES_H

#ifndef TED_HOST
#include <exec/types.h>
#else
#include <stdint.h>
typedef uint8_t   UBYTE;
typedef int8_t    BYTE;
typedef uint16_t  UWORD;
typedef int16_t   WORD;
typedef uint32_t  ULONG;
typedef int32_t   LONG;
typedef void     *APTR;
typedef char     *STRPTR;
typedef int16_t   BOOL;        /* exec: short */
#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif
#ifndef NULL
#define NULL ((void *)0)
#endif
#endif

/* functions that never return (outmem: longjmp into mainedit) */
#define NORETURN __attribute__((noreturn))

/* a zero-initialised global outside the a4 area (-fbaserel: data and bss
   are one hunk of at most 65,534 bytes, which TED and the compiler are to
   share, change compiler-static-library design D2): __far puts it into a
   HUNK_BSS of its own (LoadSeg clears it, also on Kickstart 1.x), addressed
   absolutely.  For the buffers of 256 bytes or more; their declarations
   carry it too (the linker refuses an a4-relative use).  Empty without
   -fbaserel and on the host.  Not for an initialised object (gcc puts it
   into .bssfar as well and the assembler refuses it).  The build checks
   the sum of the a4 areas (cmake/check-a4-area.cmake). */
#ifdef __baserel__
#define FAR_BSS __far
#else
#define FAR_BSS
#endif

/* AmigaDOS file handles/locks are BPTRs (LONG); the core only passes them
   on to the file hooks.  0 = no file. */
typedef LONG tedfh;

#endif
