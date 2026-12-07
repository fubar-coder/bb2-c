/*
 * exprmatrix.h - the expression matrix of blitz2 (OpenSpec change
 * expression-type-matrix, spec testing/expression-matrix): the description
 * of the matrix read from a text, its cells (context x operator x operand
 * kinds in order x value set, each with a unique key), and the Blitz
 * sources that print one keyed line per cell (design decision 8), split
 * into sources of at most N cells.
 *
 * The description (tools/exprmatrix/README.md, "The description"), one
 * directive per line, '#' starts a comment, words separated by blanks:
 *
 *   cells-per-source N          at most N cells per source (default 100)
 *   dim N                       the last element of the index arrays (300)
 *   values SET KIND=VALUE...    the operand values of the value set SET
 *   counts SET KIND=VALUE...    the right operand of the shifts and ^ in SET
 *   block NAME                  starts a block (an operator group)
 *   contexts CTX...             the block's contexts
 *   binary OP...                its operators of two operands
 *   unary OP...                 its operators of one operand
 *   kinds KIND...               its operand kinds (both sides)
 *   sets SET...                 its value sets
 *   cell SET CTX OP KIND [KIND] one cell of the block, given by itself
 *
 * A block makes the product of its sets, contexts, operators and kinds
 * (two operands: every ordered pair of its kinds), and its cell lines.
 * The product leaves out the combinations BASIC has no meaning for: a
 * string with a number, a string under an operator other than + and the
 * comparisons, a string + outside Print, a string under a unary operator;
 * a cell line with one of them is an error.
 *
 * Kinds: b w l q f (Byte, Word, Long, Quick, Float variables), s (a
 * string variable), cb cw cl (constants of Byte, Word and Long size), cf
 * (a constant with a fraction).  Operators: + - * / MOD ^ AND OR EOR LSL
 * LSR ASL ASR = <> < <= > >= (binary), - NOT (unary); words in any case.
 * Contexts: db dw dl dq df (destination Byte to Float), pl pw pq pf (a
 * parameter Long, Word, Quick, Float), if, i1 (the first array index), i2
 * (a later index), print.
 *
 * A key is CTX-OP-KIND[-KIND]-SET with OP one of add sub mul div mod pow
 * and or eor lsl lsr asl asr eq ne lt le gt ge (binary), neg not (unary):
 * "dl-mul-q-l-A" is r.l=q*l with the values of set A.  A key made twice is
 * an error.  A source holds the cells of one block, set and context, in
 * the order of the description; its name is BLOCK-CTX-SET-NN (NN from
 * 01), at most EM_NAME_MAX characters.
 */
#ifndef EXPRMATRIX_H
#define EXPRMATRIX_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum em_kind { EM_B, EM_W, EM_L, EM_Q, EM_F, EM_S, EM_CB, EM_CW, EM_CL, EM_CF, EM_NKINDS };

enum em_op {
    EM_ADD, EM_SUB, EM_MUL, EM_DIV, EM_MOD, EM_POW, EM_AND, EM_OR, EM_EOR,
    EM_LSL, EM_LSR, EM_ASL, EM_ASR, EM_EQ, EM_NE, EM_LT, EM_LE, EM_GT, EM_GE,
    EM_NEG, EM_NOT, EM_NOPS
};

enum em_ctx {
    EM_DB, EM_DW, EM_DL, EM_DQ, EM_DF, EM_PL, EM_PW, EM_PQ, EM_PF,
    EM_IF, EM_I1, EM_I2, EM_PRINT, EM_NCTX
};

enum {
    EM_NAME_MAX = 25,           /* a source name, without ".bas" (AmigaDOS: 30 with ".exe" and more) */
    EM_KEY_MAX = 40,            /* a key, with its 0 */
    EM_PER_SOURCE_DEFAULT = 100,
    EM_DIM_DEFAULT = 300
};

/* a value set: the text of each kind's value and count (NULL: not given) */
struct em_set {
    char *name;
    int line;
    char *value[EM_NKINDS];
    char *count[EM_NKINDS];
};

struct em_cell {
    enum em_ctx ctx;
    enum em_op op;
    enum em_kind left;
    int right;                  /* enum em_kind, -1 for a unary operator */
    size_t set;                 /* index into em_matrix.sets */
    size_t block;               /* index into em_matrix.blocks */
    int line;                   /* the line of the block or the cell line */
    char key[EM_KEY_MAX];
};

struct em_block {
    char *name;
    int line;
};

/* a measured Float power: what the original's SPPow gives for two Float
   operands (em_value.sig), the FFP bits */
struct em_pow {
    unsigned long long sig;
    uint32_t bits;
};

struct em_matrix {
    struct em_set *sets;
    size_t nsets;
    struct em_block *blocks;
    size_t nblocks;
    struct em_cell *cells;
    size_t ncells;
    long per_source;
    long dim;
    /* the measured Float powers, sorted by sig (not owned; NULL: none):
       the model of EM_R_TSR takes the power of a ^ it does not know
       whose conversion is not the one before the rework (EM_F_POWCONV)
       or which is an array index from them (em_pows) */
    const struct em_pow *pows;
    size_t npows;
};

/* a generated Blitz source (text, LF line ends) */
struct em_source {
    char *name;                 /* BLOCK-CTX-SET-NN, without ".bas" */
    char *text;
    size_t ncells;
};

/* the names of the description and the keys */
const char *em_kind_name(enum em_kind k);
const char *em_op_name(enum em_op o);         /* the key part: add, ..., neg, not */
const char *em_op_text(enum em_op o);         /* the Blitz text: +, MOD, NOT, ... */
const char *em_ctx_name(enum em_ctx c);
int em_op_is_unary(enum em_op o);
int em_op_is_compare(enum em_op o);

/*
 * Reads the description (len bytes of text; file names the messages:
 * "FILE:LINE: message") into *m.  Returns 0; 1 with one line per error in
 * *errors (malloc'd, the caller frees it) and *m empty; -1 out of memory.
 */
int em_parse(const char *text, size_t len, const char *file, struct em_matrix *m, char **errors);
void em_free(struct em_matrix *m);

/*
 * The sources of the matrix, at most per_source cells each (<= 0: the
 * description's cells-per-source); desc is the description's name for the
 * header of each source.  Returns 0; 1 with the errors in *errors (a source
 * name too long); -1 out of memory.
 */
int em_generate(const struct em_matrix *m, const char *desc, long per_source, struct em_source **out,
                size_t *nout, char **errors);
void em_sources_free(struct em_source *s, size_t n);

/*
 * The text of one source of the cells (n >= 1, one value set and one
 * context): head (comment lines, each ending in a newline), the variables,
 * the context's setup and one line per cell, then End.  seterr: every cell
 * behind a SetErr handler that prints "KEY !runtime" and goes on behind
 * the cell (the checked index cells: a runtime error outside the array).
 * line_of (n entries, or NULL): the line of each cell.  malloc'd; NULL out
 * of memory.
 */
char *em_source_text(const struct em_matrix *m, const struct em_cell *const *cells, size_t n, const char *head,
                     int seterr, int *line_of);

/*
 * The source of a test of the BASIC test model of the cells (n >= 1, one
 * value set and one context; tests/README.md, "Tests that judge
 * themselves"): head (comment lines, each ending in a newline), the
 * statement of a parameter context (it stores its argument in the global
 * gT), and the case "cells": the variables, the context's setup and per
 * cell its line with a check named by the cell's key whose expected value
 * is expect[i] (a Long constant: a Quick or Float destination or
 * parameter checks its raw bits, an If 1 or 0, a checked index cell -1
 * for the runtime error); a Print cell prints "KEY VALUE" and has no
 * check (expect may be NULL).  seterr: every index cell behind a SetErr
 * handler that leaves -1 and goes on behind the cell, ClrErr at the end.
 * malloc'd; NULL out of memory.
 */
char *em_case_text(const struct em_matrix *m, const struct em_cell *const *cells, size_t n, const char *head,
                   const char *const *expect, int seterr);

/*
 * The model (model.c, design decision 7): the value a cell prints by a set
 * of rules.  The rules are flags; the original's set is EM_RULES_ORIG
 * (blitz2 1.95 with the CD's libraries), the fixed one EM_RULES_FIXED.
 */
enum {
    EM_R_CDLIB = 1 << 0,        /* the CD's libraries (else the port's C libraries, #199 #233 #234 fixed) */
    EM_R_1177 = 1 << 1,         /* comparisons with their own values (#1177) */
    EM_R_1186 = 1 << 2,         /* the cut fraction literal left of a comparison is a Float (#1186) */
    EM_R_1178 = 1 << 3,         /* Quick arithmetic by variant C (#1178) */
    EM_R_1179 = 1 << 4,         /* every array index a Long (#1179) */
    EM_R_1187 = 1 << 5,         /* a Float condition tests the value (#1187) */
    EM_R_1188 = 1 << 6,         /* a fraction constant keeps its fraction under a Byte type (#1188) */
    EM_R_1189 = 1 << 7,         /* ^ with a negative base and a whole exponent keeps the sign (#1189) */
    EM_R_1209 = 1 << 8          /* AND OR EOR NOT under a Quick type so far on the whole parts (#1209) */
};
/* a Byte AND, OR, EOR is a Word operation, so it leaves no stale upper
   byte (#1218, #1217); beyond the 32 bits that the rules below use */
#define EM_R_1218 (1ull << 32)
#define EM_RULES_ORIG EM_R_CDLIB
#define EM_RULES_PORTCD (EM_R_CDLIB | EM_R_1177)    /* the port as measured, CD's libraries */
#define EM_RULES_PORT EM_R_1177                     /* the port as measured, C libraries */
#define EM_RULES_PORTNOW (EM_R_1177 | EM_R_1186 | EM_R_1178 | EM_R_1179 | EM_R_1187 | EM_R_1188 | EM_R_1189 | EM_R_1209 | EM_R_1218)  /* the port before the rework, C libraries: the flow of the type so far with the fixes (EM_RULES_PORTFIX: this commit) */
/* the port's rules when the matrix was committed: the cells of an issue
   fixed later (a rule outside this set) stay in their bug-orig tests, which
   get fixed-orig = N (expect.c, option T1) */
#define EM_RULES_MATRIX (EM_R_1177 | EM_R_1186 | EM_R_1187)
/* the fixes made in the C libraries (#1189: mathtranslib's power): the
   port with the CD's libraries keeps the original's rule there */
#define EM_RULES_LIBFIX EM_R_1189
#define EM_RULES_FIXED (EM_R_1177 | EM_R_1186 | EM_R_1178 | EM_R_1179 | EM_R_1187 | EM_R_1188 | EM_R_1189 | EM_R_1209 | EM_R_1218)

/* what keeps a value from being exact or known (the question classes of
   design decision 7) */
enum {
    EM_F_D1 = 1 << 0,           /* a Float condition of the original: what d1 holds (#1187) */
    EM_F_POW = 1 << 1,          /* ^ (mathtrans SPPow, not modelled) */
    EM_F_OVF = 1 << 2,          /* Q-A: an overflow of a result or a conversion */
    EM_F_BITQ = 1 << 3,         /* Q-C: AND OR EOR NOT or a shift with a Quick or Float operand */
    EM_F_MODNF = 1 << 4,        /* Q-D: MOD with negative or fractional operands */
    EM_F_POWINT = 1 << 5,       /* Q-E: ^ with whole-number types */
    EM_F_POWNEG = 1 << 6,       /* ^ with a negative base and a fractional exponent: baseline (#1189 fixes whole exponents) */
    EM_F_POWSIGN = 1 << 7,      /* EM_R_1189: the sign of an odd power applied to what SPPow gives */
    EM_F_MODLF = 1 << 8,        /* a MOD in Long or Float (domodl, domodf: not folded; #1049) */
    EM_F_POWCONV = 1 << 9       /* EM_R_TSR: ^ whose conversion to the destination is not the one of the
                                   rules before (a Float beyond the Long range wrapped, one beyond the Quick
                                   range saturated): the value of the measured power (em_matrix.pows)
                                   converted, "?c" where SPPow is not known and not measured */
};

enum { EM_TEXT_MAX = 48 };

/* the value of a cell as the measurement records it: the printed value,
   "T"/"F", "!noncompile", "!runtime", "!outside", "!garbage", or "?"
   (not known: EM_F_D1, EM_F_POW); "?-" is not known either, but the
   negation of what the original's SPPow gives (EM_F_POWSIGN, #1189) */
struct em_value {
    char text[EM_TEXT_MAX];
    unsigned flags;
    unsigned long long sig;     /* EM_F_POW: the bits of the two Float operands of ^ */
    int type;                   /* the type so far after the last operation (1 Byte, 2 Word, 3 Long, 4 Quick,
                                   5 Float, 7 string as ET_* of exprtype.h); 0: no expression evaluated (a
                                   cell the model refuses, an index cell) */
};

/*
 * The value of cell c by the rules; checked: runtime error checking on (an
 * index cell's value with it, else without, design decision 8).
 */
void em_model(const struct em_matrix *m, const struct em_cell *c, uint64_t rules, int checked, struct em_value *out);

/*
 * The measured cell table (classify.c): one line per cell, tab separated,
 * "key source" and the values of the nine columns below (the header line
 * "key\t..." skipped); a value is a printed value or !noncompile[:MESSAGE],
 * !runtime[:MESSAGE], !outside, !garbage[:VALUE]; the checked columns are
 * empty for a cell that is no index cell.
 */
enum {
    EM_C210, EM_C195, EM_PORTCD, EM_CLIB, EM_AB3,
    EM_C210_ON, EM_C195_ON, EM_PORTCD_ON, EM_CLIB_ON, EM_NCOLS
};

struct em_row {
    char *key;
    int line;
    char v[EM_NCOLS][EM_TEXT_MAX];      /* normalised as em_model gives values */
    int has[EM_NCOLS];
};

struct em_table {
    struct em_row *rows;
    size_t n;
};

const char *em_col_name(int col);

/* Returns 0; 1 with one line per error in *errors (malloc'd): a line
   without the 11 fields, a bad value; -1 out of memory. */
int em_table_parse(const char *text, size_t len, const char *file, struct em_table *t, char **errors);
void em_table_free(struct em_table *t);

/* the result of em_classify (malloc'd texts) */
struct em_classified {
    char *table;                /* the cell table with a class per cell (TSV) */
    char *questions;            /* expr-matrix-questions.md */
    char *report;               /* counts per class and question, the model's mismatches */
    size_t mismatches;          /* original rules against 1.95 */
    size_t port_mismatches;     /* the port's rules against the port's measurement */
};

/*
 * Classifies every cell of table t (design decision 6): agree, baseline
 * (the original's measured value where no recorded rule covers the
 * cell), fixed-N, open-N, port, new, question (with its class Q-B, Q-E or
 * Q-F), noncompile.
 * Returns 0; 1 with the errors in *errors (a key that is no cell, a cell
 * measured twice or not at all, an index cell without its checked
 * values); -1 out of memory.
 */
int em_classify(const struct em_matrix *m, const struct em_table *t, struct em_classified *out, char **errors);
void em_classified_free(struct em_classified *c);

/* the class of a cell as em_classes gives it */
struct em_class {
    const struct em_cell *cell;
    char cls[48];               /* agree, baseline, fixed-N, open-N, port, new, question, noncompile */
    char issues[32];            /* the issues whose fixed rules change the value, "1178+1189" */
    char q;                     /* the question class 'B', 'E', 'F' (0: none) */
    int base;                   /* the expected value is the original's measured one */
    int chk;                    /* an index cell with its checked values */
    char exp[EM_TEXT_MAX], exp_on[EM_TEXT_MAX];         /* the expected value (unchecked, checked) */
};

/* The classes of the rows of t, in their order (*out: t->n entries,
   malloc'd); as em_classify: 0, 1 with the errors, -1 out of memory. */
int em_classes(const struct em_matrix *m, const struct em_table *t, struct em_class **out, char **errors);

/*
 * The committed tests of the matrix (expect.c, task 3.1 of the change).
 * meas: the measured values the model cannot compute (em_measured); every
 * other value is the model's.  The files (paths relative to the root of
 * the source tree, LF line ends): the tests of the BASIC test model of the
 * agreement, baseline and fixed cells, the bug-orig tests of the open
 * cells (and of the cells of an issue fixed after the matrix was
 * committed, EM_RULES_MATRIX, with fixed-orig = N), the tests of the
 * refused cells with their data sources, the AmiBlitz3 cases and the list
 * of the cells left out and the named cells of the decided rule of
 * expr-tree-5 (README.md, "expect").  *report: the counts.  Returns 0; 1 with the
 * errors in *errors; -1 out of memory.
 */
struct em_file {
    char *path;
    char *text;
};
int em_expect(const struct em_matrix *m, const char *desc, const struct em_table *meas, struct em_file **files,
              size_t *nfiles, char **report, char **errors);
/* as em_expect, with the port's rules port in place of EM_RULES_PORTFIX
   (the tests of a rule set in which an issue is fixed) */
int em_expect_port(const struct em_matrix *m, const char *desc, const struct em_table *meas, uint64_t port,
                   struct em_file **files, size_t *nfiles, char **report, char **errors);
void em_files_free(struct em_file *f, size_t n);

/* the directories and name patterns of the files em_expect owns: a file
   of these is stale when em_expect does not write it */
int em_expect_owns(const char *path);

/* The rows of the measured table t that em_expect needs (the values the
   model does not know, AmiBlitz3's where it differs from 1.95), as a
   table with the header line; malloc'd, NULL out of memory. */
char *em_measured(const struct em_matrix *m, const struct em_table *t);

/* The measured Float powers of the table t (Q10 of type-system-rework,
   way 1): per cell of ^ under a Float destination (df) with a measured
   1.95 value (column c195) the sig of its operands by the original's
   rules (em_model, EM_RULES_ORIG) and those bits, sorted by sig, one entry
   per sig.  *out malloc'd (NULL and *n 0 when there is none).  Returns 0;
   1 with one line per error in *errors (a value that is no FFP, two cells
   with the same operands and other bits); -1 out of memory. */
int em_pows(const struct em_matrix *m, const struct em_table *t, struct em_pow **out, size_t *n, char **errors);

/* the port of this commit, C libraries: the rules of type-system-rework,
   EM_RULES_TSR below (expect.c keeps the classes and the named cells of
   EM_RULES_PORTNOW, the port before the rework; task 6.1) */
#define EM_RULES_PORTFIX EM_RULES_TSR

/*
 * The rules of the OpenSpec change type-system-rework (model.c, "the rules
 * of type-system-rework"; written from the change's spec delta
 * compiler/expression-types): every operation typed by its operator and
 * its operands, the destination only converting the finished value except
 * for the named exceptions.  EM_R_TSR replaces the typing of every
 * expression without a string; the other rules of EM_RULES_TSR are the
 * port's (the C libraries) for the string cells it leaves to them. 
 */
#define EM_R_TSR (1ull << 38)
/* modlib of the C libraries with the floor Mod (Fixed #1197, task 4.7 of
   type-system-rework): the original compiler with the C libraries (the
   corpus's 2.10 with them, expect.c); the port's rule sets before the
   rework keep the C libraries of their time */
#define EM_R_1197 (1ull << 39)
#define EM_RULES_TSR (EM_R_TSR | EM_RULES_FIXED)

/*
 * An expression as a tree, for the expressions the matrix has no cell for
 * (chains, a compound left operand).  text is BASIC: variables (a name,
 * its type the suffix .b .w .l .q .f or the one in vars, else Quick),
 * constants (decimal, with a point, $hex, %bin), the binary operators of
 * the matrix and & |, with blitz2's precedences (AND OR EOR, comparisons,
 * + -, * /, & | MOD, shifts, ^; left to right), a minus before an
 * element, NOT (the rest of the expression), brackets.  vars: blank
 * separated NAME[.T]=VALUE, the values of the variables.  Returns 0; 1
 * with the message in *error (malloc'd); -1 out of memory.
 */
struct em_expr;
int em_expr_parse(const char *text, const char *vars, struct em_expr **out, char **error);
void em_expr_free(struct em_expr *x);
/* the expression of cell c as a tree (*out, em_expr_free); 1 for a string
   cell (left to the port's rules), -1 out of memory */
int em_cell_expr(const struct em_matrix *m, const struct em_cell *c, struct em_expr **out);

/* the types of one operation as a rule set decides them (ET-like letters:
   0 none, 1 Byte .. 5 Float as the T* of model.c) */
struct em_optype {
    int op;                     /* enum em_op; -1: no operation recorded */
    int lfrom, las, lraw;       /* the left operand: its own type, the type it is taken in, a raw Quick */
    int rfrom, ras, rraw;
    int path;                   /* 'p' plain, 'm' exact with the fraction (#1178), 'x' a Long and a Quick
                                   compared exactly, 'c' a comparison, the lower one up */
    int result;                 /* the type after it */
};

/* the value of an expression under ctx (not an index context) by rules,
   with the typing of every operation (sig: one entry per operation in
   post order, "OP LFROM>LAS RFROM>RAS PATH RESULT;"; under EM_R_TSR the
   class of every node in post order and the places of the exceptions,
   model.c's tsr_sig) and the one of the last (top) operation */
struct em_exprval {
    struct em_value v;
    char sig[1024];
    char cells[1024];           /* the cell of each operation: "OP WANT LFROM RFROM;" (k a constant) */
    struct em_optype top;
    int nops;
};
void em_expr_eval(const struct em_expr *x, enum em_ctx ctx, uint64_t rules, struct em_exprval *out);

/* the model's Motorola FFP routines (mathffp's SPFlt, SPAdd, SPSub,
   SPMul, SPDiv), for the host tests of the compiler's Float fold */
uint32_t em_ffp_flt(int32_t v);
uint32_t em_ffp_add(uint32_t a, uint32_t b);
uint32_t em_ffp_sub(uint32_t a, uint32_t b);
uint32_t em_ffp_mul(uint32_t a, uint32_t b);
uint32_t em_ffp_div(uint32_t a, uint32_t b);

#ifdef __cplusplus
}
#endif

#endif
