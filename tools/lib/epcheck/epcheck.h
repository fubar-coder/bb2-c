/*
 * epcheck.h - the check of the __entrypoint routines of a Blitz library
 * (BLITZ_ENTRYPOINT, libs/include/blitzlib.h): a C function that GCC
 * compiles without saving the callee-saved registers d2-d7/a2/a6.  Such
 * a routine is a token table entry only (BLITZ_ALIAS_EP); the check reads
 * the objects of the library as the toolchain's objdump prints them and
 * refuses:
 *   - a routine that writes a6 without saving it at its start (the
 *     register rule needs a6 kept, GCC gives it free in __entrypoint);
 *   - a call or jump into a routine from other code of the object (except
 *     a BLITZ_EP_CALL, marked by a ___blitz_epcall_ symbol at the branch): GCC
 *     does not know at the call site that the routine keeps nothing, and
 *     identical code folding would turn a plain function with the same
 *     body into a jump to it (the minimum toolchain does not fold an
 *     __entrypoint routine, cmake/check-toolchain.cmake);
 *   - a routine that begins with a jump into another routine (folded the
 *     other way round).
 * A routine is marked by the global symbol ___blitz_entrypoint_NAME at its
 * address (BLITZ_ALIAS_EP); it ends at the next symbol of the section.
 * Data in the code (texts, tables) is disassembled too, so a text can
 * show as a branch into a routine.  The compiler's assembler output of
 * the object (epcheck_asm) says which symbols are data: a label whose
 * first statement is a data directive (.ascii, .word, ...) begins data,
 * up to the next symbol of the section, and nothing there is taken for
 * an instruction.  Without it, only what objdump shows at an odd offset
 * is skipped.
 */
#ifndef EPCHECK_H
#define EPCHECK_H

#include <stdio.h>

#ifdef __cplusplus
extern "C" {
#endif

/* the prefix of the marker symbol of an __entrypoint routine */
#define EPCHECK_MARKER "___blitz_entrypoint_"
/* the prefix of the marker symbol BLITZ_EP_CALL puts at its `jsr`: a branch
   into a routine at such an address is allowed (it declares the clobbers) */
#define EPCHECK_CALL_MARKER "___blitz_epcall_"

/* the compiler's assembler output (gcc -S) of one object of the file:
   member is the object's name as objdump names it (the archive member) */
struct epcheck_asm {
    const char *member;
    const char *text;
};

/**
 * @brief Check the __entrypoint routines of an archive or object.
 * @param symtab  the output of objdump -t of the file
 * @param disasm  the output of objdump -d --no-show-raw-insn of the file
 * @param asms    the assembler output of its objects (may be NULL): their
 *                data labels; an object without one has no data known
 * @param nasms   the number of asms
 * @param report  the findings, one line each, prefixed with "OBJECT: "
 * @param nroutines  out (may be NULL): the routines found
 * @return the number of findings; -1 = out of memory
 */
long epcheck_text(const char *symtab, const char *disasm, const struct epcheck_asm *asms,
                  size_t nasms, FILE *report, long *nroutines);

/**
 * @brief The data labels of the compiler's assembler output: the labels
 *        whose first statement (behind further labels, comments and the
 *        directives that place nothing: .globl, .even, .align, ...) is a
 *        data directive (.ascii, .asciz, .byte, .word, .long, .skip, dc.X,
 *        ...).  A section directive or an instruction ends the labels
 *        before it as no data.
 * @param text   the assembler text
 * @param names  out: the names without quotes (free each and the array;
 *               NULL when there is none)
 * @param n      out: the number of names
 * @return 0; -1 = out of memory (nothing to free)
 */
int epcheck_data_labels(const char *text, char ***names, size_t *n);


#ifdef __cplusplus
}
#endif

#endif
