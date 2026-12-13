/*
 * rpcheck.h - the check that the libraries' -mregparm=2 changes no
 * function that assembler calls (cmake/BlitzLibrary.cmake, #1371).
 *
 * With -mregparm a C function takes its first integer and pointer
 * arguments in d0/d1 and a0/a1 instead of on the stack; a parameter with
 * BL_REG (an explicit register) keeps its register.  A C caller follows
 * the prototype, assembler does not: a function that assembler calls (a
 * thunk's `jsr _f`, `bsr _f` in an assembler block, a BLITZ_ALIAS
 * `.set`) must keep its interface, so it has BL_REG on every parameter
 * (or no parameter, or takes them on the stack by an attribute).
 *
 * The input is the compiler's assembler output of every source of the
 * library twice, with -mmangle-regparm (a function that takes arguments
 * in registers is named after them, `_d0a0@f`, or `@f` where they are
 * the ones SAS/C's __regargs gives): with the library's options and with
 * -mregparm=0 added.  A function whose name differs between the two has
 * an interface that -mregparm changes.  The references from assembler
 * are the names in the assembler text of the sources (between #APP and
 * #NO_APP): `_f`, or the mangled name an "i" operand prints.  A reference
 * to such a function is a finding.  The functions are those the
 * library's sources define; a call through a function pointer in
 * assembler is not seen.
 */
#ifndef RPCHECK_H
#define RPCHECK_H

#include <stddef.h>
#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* one source of the library: its name (for the report) and the two
   assembler outputs */
struct rpcheck_unit {
    const char *name;
    const char *with;           /* the library's options, -mmangle-regparm */
    const char *without;        /* the same and -mregparm=0 */
};

/**
 * @brief Check the units of one library.
 * @param units   the sources of the library
 * @param n       their number
 * @param report  the findings, one line each: "UNIT: LINE: ..."
 * @return the number of findings; -1 = out of memory
 */
long rpcheck_text(const struct rpcheck_unit *units, size_t n, FILE *report);

#ifdef __cplusplus
}
#endif

#endif
