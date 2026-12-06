/*
 * ext_bb2.h - BB2's bodies of the AB3-specific extension points (ext.h):
 * every point handles nothing, so the chunk files do what blitz2.s does;
 * the data are BB2's.  One copy of each body, in one of two forms that
 * ext.h chooses with the macros EXT_BB2 (a function's storage class),
 * EXT_BB2_DATA (a data object's) and EXT_BB2_CONST:
 *
 *   AB3 mode off  ext.h includes this header: static inline functions and
 *                 static const objects, compiled into their callers
 *   AB3 mode on   ext_bb2.c includes it: the out-of-line definitions that
 *                 blitz2-compiler and ted link, blitz2-ab3 links the AB3
 *                 modules (ab3*.c) instead
 *
 * The points a remaining program implements (the warnings, the includes)
 * are not here: ext_bb2ed.c (the editor), compargs.c and cliinc.c
 * (blitz2-compiler).
 */
#ifndef EXT_BB2_H
#define EXT_BB2_H

#include "structs.h"    /* struct proc, struct token */

/* main.c: the token list of BB2 mode (main.h) */
extern struct tokimage tokimg;

EXT_BB2_DATA struct token *EXT_BB2_CONST ext_toklist = (struct token *)&tokimg;
EXT_BB2_DATA UWORD EXT_BB2_CONST ext_mathq = 247-55;

EXT_BB2 BOOL ext_makelibs(BOOL *ok)
{
    return FALSE;
}

EXT_BB2 BOOL ext_loadlibs(struct node **tail)
{
    return FALSE;
}

EXT_BB2 BOOL ext_loaduserlibs(struct node *tail)
{
    return FALSE;
}

EXT_BB2 void ext_freelibs(void)
{
}

EXT_BB2 BOOL ext_libsmissing(void)
{
    return FALSE;
}

EXT_BB2 void ext_resbegin(void)
{
}

EXT_BB2 BOOL ext_loadres(struct resentry *res)
{
    return FALSE;
}

EXT_BB2 void ext_compilestart(void)
{
}

EXT_BB2 BOOL ext_incdevice(void)
{
    return TRUE;
}

EXT_BB2 UWORD ext_incname(UWORD len)
{
    return len;
}

EXT_BB2 BOOL ext_xinclude(UWORD len)
{
    return FALSE;
}

EXT_BB2 void ext_newtoken(UWORD tok)
{
}

EXT_BB2 BOOL ext_funcstmt(const struct proc *p)
{
    return FALSE;
}

EXT_BB2 void ext_passstart(void)
{
}

EXT_BB2 BOOL ext_token(UWORD c)
{
    return FALSE;
}

EXT_BB2 BOOL ext_newsyntax(void)
{
    return FALSE;
}

EXT_BB2 BOOL ext_macargs(struct macro *m, UBYTE **pp, WORD *narg)
{
    return FALSE;
}

EXT_BB2 BOOL ext_namelabel(UWORD c)
{
    return FALSE;
}

EXT_BB2 void ext_dotlabel(UWORD c)
{
}

EXT_BB2 UWORD ext_stmtprefix(UWORD c)
{
    return c;
}

EXT_BB2 BOOL ext_comment(void)
{
    return FALSE;
}

EXT_BB2 BOOL ext_letter(UWORD c)
{
    return FALSE;
}

EXT_BB2 UWORD ext_cnifstart(UWORD c)
{
    return c;
}

EXT_BB2 void ext_cnifend(void)
{
}

EXT_BB2 BOOL ext_asmshortbra(void)
{
    return TRUE;
}

EXT_BB2 BOOL ext_modpow2(void)
{
    return TRUE;
}

EXT_BB2 BOOL ext_constant(UWORD len, ULONG *value)
{
    return FALSE;
}

EXT_BB2 BOOL ext_shared(UWORD c)
{
    return FALSE;
}

EXT_BB2 struct var *ext_sharedvar(UWORD len)
{
    return NULL;
}

EXT_BB2 void ext_nextline(void)
{
}

EXT_BB2 void ext_passend(void)
{
}

EXT_BB2 BOOL ext_savefile(void)
{
    return FALSE;
}

EXT_BB2 BOOL ext_result(int *rc)
{
    return FALSE;
}

/* a command-line run (blitz2-compiler): as TED */

EXT_BB2 BOOL ext_cliload(const struct ab3job *job, int *ok)
{
    return FALSE;
}

EXT_BB2 int ext_clioptions(const struct ab3job *job, const UBYTE *src, LONG slen, int type,
                   const UBYTE *xb, LONG xlen, const char *xtraname, struct xtra *x)
{
    return 0;
}

EXT_BB2 BOOL ext_clitokfile(const struct ab3job *job, const char *name, ULONG *len, ULONG *nh,
                    UBYTE **lines)
{
    return FALSE;
}

EXT_BB2 BOOL ext_clidone(const struct ab3job *job)
{
    return FALSE;
}

/* AB3 mode's strings (change ab3-mode-g3) */

EXT_BB2 BOOL ext_strescape(UWORD *len)
{
    return FALSE;
}

/* Dc.b strings (ab3-mode-g3 task 3.1) */

EXT_BB2 BOOL ext_dcbescape(void)
{
    return FALSE;
}

/* AB3 mode's type rules (change ab3-pointer-assign) */

EXT_BB2 void ext_assignstart(void)
{
}

EXT_BB2 void ext_evalvalue(ULONG code, UWORD flags)
{
}

EXT_BB2 void ext_assigncheck(UWORD vartype)
{
}

/* AB3 mode's character literals (change ab3-mode-g3) */

EXT_BB2 BOOL ext_element(UWORD c, UWORD *type, UWORD *ret)
{
    return FALSE;
}

/* AB3 mode's macros (change ab3-mode-g3) */

EXT_BB2 void ext_macrodef(BOOL on)
{
}

EXT_BB2 void ext_macrotoken(UWORD c, UWORD next)
{
}

EXT_BB2 UWORD ext_macrolineend(void)
{
    return 0;
}

/* AB3 mode's procedures (change ab3-mode-g4) */

EXT_BB2 BOOL ext_procrettype(UWORD *mode)
{
    return FALSE;
}

EXT_BB2 void ext_procfast(void)
{
}

EXT_BB2 void ext_procdef(struct proc *p)
{
}

EXT_BB2 UWORD ext_procoptional(const struct proc *p, UWORD npar, UWORD c)
{
    return c;
}

EXT_BB2 UWORD ext_procmax(void)
{
    return 7;
}

EXT_BB2 BOOL ext_procparam(UWORD npar, UWORD partype, WORD off)
{
    return FALSE;
}

EXT_BB2 BOOL ext_procentry(const struct proc *p, const UWORD *st)
{
    return FALSE;
}

EXT_BB2 UWORD ext_procstackbytes(const struct proc *p)
{
    return (UWORD)((p->nparams >> 4) << 2);
}

EXT_BB2 BOOL ext_procclrloc(const struct proc *p)
{
    return TRUE;
}

EXT_BB2 void ext_procstatics(const struct proc *p)
{
}

EXT_BB2 ULONG ext_proctype(const struct proc *p)
{
    return (UBYTE)p->rettype;
}

EXT_BB2 BOOL ext_procnoargs(const struct proc *p)
{
    return FALSE;
}

EXT_BB2 void ext_procargs(const struct proc *p)
{
}

EXT_BB2 BOOL ext_procdefaults(const struct proc *p, UWORD n)
{
    return FALSE;
}

EXT_BB2 void ext_strpointer(void)
{
}

#endif
