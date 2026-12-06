/*
 * stackcheck.h - the compiler's stack check (Fixed (#1267), a bug of the
 * port: the original has no C recursion).  The C expression evaluator
 * recurses: the parser's nesting (evalbuild, element, a level of
 * exprtree_climb), a CNIF or CSIF after another on one line (docnif,
 * docsif), the typing pass over the finished tree (its walks in eval.c,
 * p5*, and in exprtyping.c) and the walks of an operand at every new
 * operator (exprtyping_isconst, p5point, p5shpoint; they loop over the
 * left operands, so a chain of one precedence, bounded only by the line,
 * is no recursion).  The limits of the original's tables (exprtree.h
 * EXPRTREE_PENDING, the 32 pending elements of eval.c, P5DEPTH) do not
 * bound their sum.  Each of these recursions calls stackcheck() where it
 * enters a level: below stacklimit the expression ends with "Expression
 * too Complex" (err at the place of the check, so the error's own path -
 * TED's requester and its OS calls - runs in the reserve as well).
 *
 * stacklimit is the lower bound of the stack in use plus a reserve
 * (main.c STACKRESERVE, STACKRESERVEDIR), 0 for no check; set where the
 * compiler's stack begins to be used (main.c b2_runonstack: runon on the
 * compiler's own stack, directly without one) and for direct mode (stmts.c
 * directcompile: the stack the line is compiled on, the part of the
 * compiler's stack lent to it, #1268, or the program's own).
 *
 * Pure C without the compiler's headers, so that exprtyping.c can use it;
 * outside the 68000 build (the host tests of exprtyping.c and exprtree.c)
 * the check is empty.
 */
#ifndef STACKCHECK_H
#define STACKCHECK_H

#ifdef __m68k__
/* the lowest stack pointer a level may begin with (0: no check) */
extern unsigned long stacklimit;

/* "Expression too Complex" (parse.c); not inlined, so that the checks
   are seen in the call graph (-fcallgraph-info, main.c STACKRESERVE) */
void stackover(void) __attribute__((noreturn, noinline));

/* the stack pointer compared with the limit in place: no register, so the
   check adds nothing to a walk's frame */
static inline __attribute__((always_inline)) void stackcheck(void)
{
    __asm__ goto("cmp.l %0,%%sp\n\tjcs %l1" : : "m"(stacklimit) : "cc" : over);
    return;
over:
    stackover();
}
#else
static inline void stackcheck(void)
{
}
#endif

#endif
