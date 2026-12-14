/*
 * rilinkedlistlib - RWE userlib 12 (Reflective Images linked list library
 * v0.91, 1995): up to five doubly linked lists of variable copies -
 * InitList, AddListItem, SetListItem, NextListItem, GetListItem,
 * PrevListItem, FirstListItem, LastListItem, AddFirstListItem,
 * AddLastListItem, DelListItem, AddrListItem, SizeOfListItem.
 *
 * C translation of rwelibsrc/Listlib/listlib4.bb; the reference is the
 * reference build of that source by blitz2 2.10 (REFERENCE "refbuild",
 * ref/rilinkedlistlib.obj: the OL RILISTLIB.OBJ plus SizeOfListItem).
 * Declarations equal (ctest rwe_declarations_rilinkedlistlib), the
 * behaviour is compared with it in libs/tests/rwe/rilinkedlistlib.c.
 * Notes: docs/rwelibs/port/rilinkedlistlib.md.
 *
 * A node (18 bytes, memlib globalloc with flags 0): next.l, prev.l,
 * pad.w, data.l (a copy of the variable, globalloc), size.l (struct
 * node).  Per list
 * the first, last and current node in tables of five longs (list# * 4
 * indexes them without a check; the tables first, last, an unused one
 * and current follow each other as in the original).  The size of a
 * variable is the word in front of it (-2(var)) minus 8 (getvarsize);
 * the copies are made by RIAmosFuncLib's CopyByte (d0 = source, d1 =
 * destination, d2 = bytes).
 *
 * NextListItem, GetListItem, AddListItem, AddLastListItem and
 * DelListItem are assembler entries (speed: a program walks its list
 * every frame, tests/perf blist; GetListItem copies the bytes itself),
 * the rest C behind thunks that keep d1/a0/a1 (the original changes d1,
 * d2, a0, a1, InitList also a2); memlib and CopyByte through ALibJsr.
 *
 * No defect: the size is the word in front of the variable minus 8 as a
 * long, so a word of less than 8 would give almost 4 GB (#736).  No
 * NEWTYPE variable has one: the compiler refuses a NEWTYPE of 32768
 * bytes or more ("Type too Big"), so memlib's length (the size + 8) of
 * a NEWTYPE variable is 8 to 32775 and fits in the word, which equals
 * the long; only an address that is not such a variable (an invalid
 * argument) has a word below 8.  Exactly 8 (an empty NEWTYPE) gives a
 * size of 0, for which CopyByte copies nothing (since #492; the
 * original's CopyByte copied 2^32 bytes).  A NEWTYPE with a field like
 * a.b[65540] is no counterexample: the port's compiler refuses it ("Type
 * too Big", compiler issue #1084), and the original compiler takes an
 * array field's count of 65536 or more modulo 65536, so that NEWTYPE is
 * 4 bytes and its word says so.
 *
 * Fixed (intended deviations):
 *   - AddFirstListItem returns -1 (the original: list# * 4, 0 for list 0)
 *     (#725).
 *   - AddFirstListItem clears prev, pad, data and size of the new node
 *     (the original wrote only its next: the rest stayed as the
 *     allocation, flags 0, left it) (#726).
 *   - AddFirstListItem makes the new node the prev of the old first node
 *     (the original wrote it into that node's next, the place of prev in
 *     v0.9: the two nodes pointed to each other, the list became a loop)
 *     (#724).
 *   - AddListItem in the middle sets the prev of the node behind the new
 *     one (the original left it pointing to the old current node: going
 *     back from there skipped the new node) (#727).
 *   - DelListItem of the first node clears the prev of the node behind it,
 *     the new first node (the original cleared its next, the place of
 *     prev in v0.9: the list ended there) (#728).
 *   - A node's size field is the size of its data: 0 for the new node of
 *     AddListItem (the original stored the size of the last variable any
 *     command looked at, or of the node DelListItem last read), the size
 *     of the new copy after SetListItem (the original left the field as
 *     it was) (#735).
 *   - DelListItem reads the node of v0.91 and frees its copy (the
 *     original still read the node of v0.9, without the pad: its "data"
 *     was the long at offset 8, the pad and the upper word of the data
 *     pointer, so it freed a wrong address, memlib's runtime error
 *     "Unable to Free Memory", and the copy was lost) (#729).
 *   - SetListItem frees the node's old copy once the new one is
 *     allocated (the original did not: each call on a node with data
 *     lost a copy until the end) (#734).
 *   - GetListItem copies the smaller of the variable's size and the
 *     node's size field (the original copied the variable's size: into a
 *     larger variable also what lay behind the copy's allocation) (#730).
 *   - A list without nodes: AddListItem, AddLastListItem, SetListItem,
 *     GetListItem, NextListItem, PrevListItem, FirstListItem,
 *     LastListItem and AddFirstListItem return 0 and change nothing, as
 *     the manual says ("0 indicates failure (no list ...)"; no list is
 *     started).  The original took the current node, 0, unchecked (only
 *     DelListItem tested it): they read and wrote from address 0 on
 *     (SetListItem wrote to address 10, PrevListItem made ExecBase the
 *     current node), and FirstListItem/LastListItem returned -1.  init
 *     clears the tables, so that a second run of a program with the
 *     library still loaded starts without the nodes of the run before
 *     (#733).
 *   - InitList on a list that is already there frees its nodes and their
 *     copies first (the original overwrote the entries: the old list was
 *     lost until the end) (#731).
 *   - The list number: with runtime error checking a list# outside 0..4
 *     is the runtime error "List number must be 0 to 4" (listnumchk, an
 *     error check area the original has not; its tables of five longs
 *     are indexed with list# * 4 unchecked); the release code is
 *     unchanged (an invalid argument; the manual: "Do NOT use list
 *     numbers of 5 or higher!") (#732).
 *
 * DelListItem on the only node frees nothing and returns 0: not a defect,
 * the command refuses to delete the last node and says so with 0.
 */
#include "blitzlib.h"
#include <stddef.h>

/* RIAmosFuncLib (75) CopyByte: index 9 of the token list of the CD's
   BSS2 RIAMOSFUNCLIB.OBJ (d0 = source, d1 = destination, d2 = bytes) */
#define TOK_copybyte ((LIB_riamosfunclib << 7) + 10)

/* entry points (thunks, defined below) */
void _initlist(void), _addlistitem(void), _setlistitem(void);
void rilinkedlistlib_nextlistitem(void), _getlistitem(void);
void _prevlistitem(void), _firstlistitem(void), _lastlistitem(void);
void _addfirstitem(void), _addlastitem(void), _dellistitem(void);
void _addrlistitem(void), _sizeoflistitem(void), rilinkedlistlib_libinit(void);
void rilinkedlistlib_libfinit(void), listnumchk(void);

BLITZ_ENTRY_DECL(init);
BLITZ_ENTRY_DECL(finit);

/* !libheader {#rilinkedlistlib,init,0,finit,0}; error field: the error
   check area of listnumchk (fixed, #732) */
BLITZ_LIBHEADER(LIB_rilinkedlistlib, init, BL_NORET, finit, BLITZ_ERROR_AREA);

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_VARPTR);
BLITZ_LIBS0();
BLITZ_SUBS(_initlist, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("InitList", "list#,var");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_addlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("AddListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_VARPTR);
BLITZ_LIBS0();
BLITZ_SUBS(_setlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("SetListItem", "list#,var");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(rilinkedlistlib_nextlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("NextListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG, BL_VARPTR);
BLITZ_LIBS0();
BLITZ_SUBS(_getlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("GetListItem", "list#,var");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_prevlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("PrevListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_firstlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("FirstListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_lastlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("LastListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_addfirstitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("AddFirstListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_addlastitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("AddLastListItem", "list#");

BLITZ_ACOMMAND(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_dellistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("DelListItem", "list#");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_LONG);
BLITZ_LIBS0();
BLITZ_SUBS(_addrlistitem, listnumchk, 0);  /* check: fixed #732 */
BLITZ_NAME("AddrListItem", "list#");

BLITZ_AFUNCTION(BL_LONG);
BLITZ_ARGS(BL_VARPTR);
BLITZ_LIBS0();
BLITZ_SUBS(_sizeoflistitem, 0, 0);
BLITZ_NAME("SizeOfListItem", "var");

BLITZ_NULLSUB_AT(finit, rilinkedlistlib_libfinit, 0, 0);
BLITZ_NULLSUB_AT(init, rilinkedlistlib_libinit, 0, 0);

BLITZ_LIBFIN();

/* ---------------------------------------------------------------- data */

/* a node of v0.91 (the addresses as longs, like the original's
   variables) */
struct node {
    ULONG next;                         /* +0 */
    ULONG prev;                         /* +4 */
    UWORD pad;                          /* +8 */
    ULONG data;                         /* +10: the copy of the variable */
    ULONG size;                         /* +14 */
};
static_assert(sizeof(struct node) == 18);
#define NODESIZE sizeof(struct node)
#define NODE(a) ((struct node *)(a))

/* the word in front of a variable: its size + 8 */
#define VARSIZEW(var) (*(UWORD *)((var) - 2))

/* _first, _last, _sizes (unused), _current: five longs each, one after
   the other; a table entry is the table's address + list# * 4 (not
   checked in the release code: a list# out of 0-4 reaches into the next
   table; listnumchk refuses it with runtime error checking, #732) */
static struct {
    ULONG first[5], last[5], sizes[5], current[5];
} tables __attribute__((used));
static_assert(sizeof tables == 20 * 4);
/* the offsets the assembler entries use (_tables+20, _tables+60) */
static_assert(offsetof(__typeof__(tables), last) == 20
              && offsetof(__typeof__(tables), current) == 60);
#define TAB(t) (*(ULONG *)((UBYTE *)tables.t + listnum))

static ULONG nodeptr, _next, _data, myvar, _size, listnum;

static ULONG globalloc(ULONG size)
{
    struct bl_regs r = { .d0 = size, .d1 = 0 };

    return BLITZ_ALIBJSR(TOK_globalloc, r);
}

static void globfree(ULONG mem, ULONG size)
{
    struct bl_regs r = { .d0 = size, .a1 = mem };

    BLITZ_ALIBJSR(TOK_globfree, r);
}

static void copybyte(ULONG src, ULONG dest, ULONG n)
{
    BLITZ_ALIBJSR_D4(TOK_copybyte, src, dest, n, 0);
}

/* getvarsize: the variable and its size (the word in front of it - 8) */
static ULONG getvarsize(ULONG var)
{
    myvar = var;
    _size = (ULONG)VARSIZEW(var) - 8;
    return _size;
}

/**
 * @brief init: clears the tables.
 *
 * Fixed (#733): the original's init did nothing, and its tables keep the
 * nodes of a run before (memlib frees them at its end) when a program is
 * run again with the library still loaded; the commands that now test
 * for a list would take those freed nodes for one.
 */
static void BLITZ_ROUTINE c_libinit(void)
{
    ULONG *t = (ULONG *)&tables;
    int i;

    for (i = 0; i < (int)(sizeof tables / 4); i++)
        t[i] = 0;
}

/**
 * @brief finit: nothing (the lists are not freed).
 * @return d0: 0
 */
static ULONG BLITZ_ROUTINE c_libfinit(void)
{
    return 0;
}

/**
 * @brief SizeOfListItem(var): the size of a variable as the list commands copy it.
 *
 * The word in front of the variable minus 8 (getvarsize); also sets the
 * "last size" the other commands use.  No defect (#736, see the file's
 * head): a word of less than 8 would give almost 4 GB, but no NEWTYPE
 * variable has one; exactly 8 gives a size of 0, for which CopyByte
 * copies nothing (since #492).
 * @param var  d0: the variable (BL_VARPTR)
 * @return d0: the size
 */
ULONG BLITZ_ROUTINE c_sizeoflistitem(ULONG var BL_REG(d0))
{
    return getvarsize(var);
}

/**
 * @brief AddrListItem(list#): the address of the current node of a list.
 *
 * A list# outside 0..4 is refused by listnumchk with runtime error
 * checking (fixed, #732); the release code does not check it.
 * @param list  d0: list# (0-4)
 * @return d0: the current node (struct node), 0 if there is none
 */
ULONG BLITZ_ROUTINE c_addrlistitem(ULONG list BL_REG(d0))
{
    listnum = list << 2;
    return TAB(current);
}

/* free every node of the list listnum and its copy, from the first node
   on, and clear the list's entries (fixed (#731): InitList did not) */
static void freelist(void)
{
    ULONG node = TAB(first), next;

    while (node) {
        next = NODE(node)->next;
        if (NODE(node)->data)
            globfree(NODE(node)->data, NODE(node)->size);
        globfree(node, NODESIZE);
        node = next;
    }
    TAB(first) = 0;
    TAB(last) = 0;
    TAB(current) = 0;
}

/**
 * @brief InitList list#,var: start a list with one node holding a copy of var.
 *
 * The node and the copy are memlib globalloc'ed (flags 0), the copy is
 * made by RIAmosFuncLib's CopyByte; list# is checked by listnumchk (#732),
 * the size as in SizeOfListItem (#736).  Fixed (#731): a list
 * that is already there is freed first, its nodes and their copies (the
 * original overwrote the entries: they were lost until the end).
 * @param list  d0: list# (0-4)
 * @param var   d1: the variable (BL_VARPTR)
 * @return d0: BB_TRUE, BB_FALSE if there is no memory (the node is freed
 *         again, the list cleared)
 */
BB_BOOL BLITZ_ROUTINE c_initlist(ULONG list BL_REG(d0), ULONG var BL_REG(d1))
{
    ULONG node;

    listnum = list << 2;
    freelist();                         /* fixed (#731): was not freed */
    getvarsize(var);
    node = globalloc(NODESIZE);
    if (!node)
        return BB_FALSE;
    nodeptr = node;
    TAB(first) = node;
    TAB(last) = node;
    TAB(current) = node;
    _data = globalloc(_size);
    if (!_data) {
        globfree(nodeptr, NODESIZE);
        TAB(first) = 0;
        TAB(last) = 0;
        TAB(current) = 0;
        return BB_FALSE;
    }
    copybyte(myvar, _data, _size);
    node = nodeptr;
    NODE(node)->next = 0;
    NODE(node)->prev = 0;
    NODE(node)->pad = 0;
    NODE(node)->data = _data;
    NODE(node)->size = _size;
    return BB_TRUE;
}


/**
 * @brief SetListItem list#,var: a new copy of var for the current node.
 *
 * Fixed (#733): without a current node (no list) 0, before anything is
 * allocated (the original wrote the copy's address to address 10).
 * Fixed (#734): the node's old copy is freed once the new one is
 * allocated (the original did not free it; without memory the old copy
 * stays).  Fixed (#735): the size field is the new copy's size (the
 * original left it as it was).
 * @param list  d0: list# (0-4)
 * @param var   d1: the variable (BL_VARPTR)
 * @return d0: BB_TRUE, BB_FALSE without a list or memory
 */
BB_BOOL BLITZ_ROUTINE c_setlistitem(ULONG list BL_REG(d0), ULONG var BL_REG(d1))
{
    ULONG mem, node, old;

    listnum = list << 2;
    if (!TAB(current))                  /* fixed (#733): was not checked */
        return BB_FALSE;
    mem = globalloc(getvarsize(var));
    if (!mem)
        return BB_FALSE;
    node = TAB(current);
    old = NODE(node)->data;
    if (old)                            /* fixed (#734): was not freed */
        globfree(old, NODE(node)->size);
    NODE(node)->data = mem;
    NODE(node)->size = _size;           /* fixed (#735): was not set */
    copybyte(myvar, mem, _size);
    return BB_TRUE;
}


/**
 * @brief PrevListItem list#: make the previous node the current one.
 *
 * Fixed (#733): without a current node (no list) 0 (the original took
 * the long at address 4, ExecBase, as the previous node).
 * @param list  d0: list# (0-4)
 * @return d0: BB_TRUE, BB_FALSE at the start (the current node stays)
 *         or without a list
 */
BB_BOOL BLITZ_ROUTINE c_prevlistitem(ULONG list BL_REG(d0))
{
    ULONG n;

    listnum = list << 2;
    if (!TAB(current))                  /* fixed (#733): was not checked */
        return BB_FALSE;
    n = NODE(TAB(current))->prev;
    if (!n)
        return BB_FALSE;
    TAB(current) = n;
    return BB_TRUE;
}

/**
 * @brief FirstListItem list#: make the first node the current one.
 *
 * Fixed (#733): without a list 0, as the manual says ("0 indicates
 * failure (no list)"; the original returned -1 always).
 * @param list  d0: list# (0-4)
 * @return d0: BB_TRUE, BB_FALSE without a list
 */
BB_BOOL BLITZ_ROUTINE c_firstlistitem(ULONG list BL_REG(d0))
{
    listnum = list << 2;
    TAB(current) = TAB(first);
    return TAB(first) ? BB_TRUE : BB_FALSE; /* fixed (#733): was always -1 */
}

/**
 * @brief LastListItem list#: make the last node the current one.
 *
 * Fixed (#733): without a list 0, as the manual says ("0 indicates
 * failure (no list)"; the original returned -1 always).
 * @param list  d0: list# (0-4)
 * @return d0: BB_TRUE, BB_FALSE without a list
 */
BB_BOOL BLITZ_ROUTINE c_lastlistitem(ULONG list BL_REG(d0))
{
    listnum = list << 2;
    TAB(current) = TAB(last);
    return TAB(last) ? BB_TRUE : BB_FALSE; /* fixed (#733): was always -1 */
}

/*
 * NextListItem, GetListItem, AddListItem, AddLastListItem and
 * DelListItem: assembler entries for speed (a program walks its list and
 * copies each node into its variable every frame, adds and deletes nodes,
 * tests/perf blist), in the original's form and without a thunk.  They
 * change d0, d1, a0 and a1 (GetListItem also d2; DelListItem keeps d1,
 * changes d0, a0 and a1), as the original does; memlib's globalloc keeps
 * a0 and a1, its globfree d1-d7 and a0.  The state the original leaves in
 * its variables (listnum, myvar, _size, nodeptr, _next, _prev, _oldnext,
 * _data) is not stored: no command reads it before it sets it itself.
 * The tables are reached pc-relative: _tables+20 is the last node of
 * list 0, _tables+60 the current one.
 *
 * NextListItem(list#) (d0): the next node becomes the current one.
 * Fixed (#733): without a current node (no list) 0 (the original took
 * the long at address 0 as the next node).  Result BB_TRUE, BB_FALSE at
 * the end (the current node stays) or without a list.
 *
 * GetListItem(list#,var) (d0, d1 = the variable): copies the current
 * node's data into the variable, as many bytes as the smaller of the
 * variable's size (the word in front of it - 8, as getvarsize) and the
 * node's size field; nothing for a count of 0 or below (as CopyByte,
 * #492).  The bytes are copied here, ascending, instead of by
 * RIAmosFuncLib's CopyByte.  Fixed (#733): without a current node (no
 * list) 0 (the original copied from the pointer at address 10).  Fixed
 * (#730): the smaller of the two sizes (the original copied as many bytes
 * as the variable has, also what lay behind the copy).  Result BB_TRUE,
 * BB_FALSE without a list or if the node has no data.
 *
 * AddListItem(list#) (d0): a new empty node (memlib globalloc, 18 bytes,
 * flags 0) behind the current one, then the current one; the last node
 * too if the current one was the last.  Fixed (#733): without a current
 * node (no list) 0, before anything is allocated (the original read and
 * wrote from address 0 on).  Fixed (#727): the prev of the node behind
 * the new one is the new node (the original left it pointing to the
 * current one).  Fixed (#735): the new node's data and size are 0 (the
 * original's size field was the last size any command looked at).
 * Result BB_TRUE, BB_FALSE without a list or memory.
 *
 * AddLastListItem(list#) (d0): the last node becomes the current one
 * (LastListItem), then AddListItem; the same results (BB_FALSE without a
 * list, fixed #733).
 *
 * DelListItem(list#) (d0): deletes the current node; the next one (the
 * previous one for the last node) becomes the current one.  Fixed (#729):
 * it reads the node of v0.91 and frees the copy (memlib globfree, data
 * and size; the node's fields are cleared) with the node (the original
 * read the node of v0.9: its data was the long at +8, the pad and the
 * upper word of the data pointer, so it freed a wrong address, memlib:
 * "Unable to Free Memory", and the copy was lost); the only node is not
 * deleted and keeps its copy: 0 (no defect; the original freed the "data"
 * before it looked).  Fixed (#728): deleting the first node clears the
 * prev of the node behind it (the original cleared its next: the list
 * ended there).  Result BB_TRUE, BB_FALSE without a current node or for
 * the only node.
 */
BLITZ_ASM_BLOCK(entries,
"   .globl  _rilinkedlistlib_nextlistitem\n"
"_rilinkedlistlib_nextlistitem:\n"
"   asl.l   #2,d0\n"
"   lea     _tables+60(pc),a0\n"            /* current */
"   move.l  0(a0,d0.l),d1\n"
"   beq.s   1f\n"                           /* fixed (#733): no list */
"   move.l  d1,a1\n"
"   move.l  (a1),d1\n"                      /* next */
"   beq.s   1f\n"
"   move.l  d1,0(a0,d0.l)\n"
"   moveq   #-1,d0\n"
"   rts\n"
"1: moveq   #0,d0\n"
"   rts\n"

"   .globl  __getlistitem\n"
"__getlistitem:\n"
"   asl.l   #2,d0\n"
"   lea     _tables+60(pc),a0\n"
"   move.l  0(a0,d0.l),d0\n"
"   beq.s   2f\n"                           /* fixed (#733): no list */
"   move.l  d0,a0\n"
"   move.l  10(a0),d0\n"                    /* data */
"   beq.s   2f\n"
"   move.l  d1,a1\n"                        /* the variable */
"   moveq   #0,d2\n"
"   move.w  -2(a1),d2\n"
"   subq.l  #8,d2\n"                        /* its size (getvarsize) */
"   move.l  14(a0),d1\n"                    /* the node's size */
"   cmp.l   d2,d1\n"
"   bhi.s   1f\n"                           /* fixed (#730): the smaller */
"   move.l  d1,d2\n"
"1: move.l  d0,a0\n"
"   tst.l   d2\n"
"   ble.s   4f\n"                           /* nothing (#492) */
"   subq.l  #1,d2\n"
"3: move.b  (a0)+,(a1)+\n"
"   dbf     d2,3b\n"
"   swap    d2\n"                           /* the count's upper word */
"   subq.w  #1,d2\n"
"   bcs.s   4f\n"
"   swap    d2\n"                           /* d2.w = $ffff: 65536 more */
"   bra.s   3b\n"
"4: moveq   #-1,d0\n"
"2: rts\n"

"   .globl  __addlastitem\n"
"__addlastitem:\n"
"   move.l  d0,d1\n"
"   asl.l   #2,d1\n"
"   lea     _tables(pc),a0\n"
"   move.l  20(a0,d1.l),60(a0,d1.l)\n"      /* current = last */

"   .globl  __addlistitem\n"
"__addlistitem:\n"
"   asl.l   #2,d0\n"
"   lea     _tables+60(pc),a0\n"
"   adda.l  d0,a0\n"                        /* the list's current entry */
"   move.l  (a0),d0\n"
"   beq.s   2f\n"                           /* fixed (#733): no list */
"   move.l  d0,a1\n"                        /* the current node */
"   moveq   #18,d0\n"
"   moveq   #0,d1\n"
"   jsr     _blitz_tok+0x80000000+" BL_STR(TOK_globalloc) "\n"
"   tst.l   d0\n"
"   beq.s   2f\n"
"   move.l  d0,(a0)\n"                      /* the new current node */
"   move.l  (a1),d1\n"                      /* the old next */
"   bne.s   1f\n"
"   move.l  d0,-40(a0)\n"                   /* the new last node */
"1: move.l  d0,(a1)\n"                      /* current->next = new */
"   move.l  d0,a0\n"
"   move.l  d1,(a0)+\n"                     /* next */
"   move.l  a1,(a0)+\n"                     /* prev */
"   clr.w   (a0)+\n"                        /* pad */
"   clr.l   (a0)+\n"                        /* data */
"   clr.l   (a0)\n"                         /* size (fixed, #735) */
"   tst.l   d1\n"
"   beq.s   3f\n"
"   move.l  d1,a1\n"
"   move.l  d0,4(a1)\n"                     /* fixed (#727): next->prev */
"3: moveq   #-1,d0\n"
"2: rts\n"

"   .globl  __dellistitem\n"
"__dellistitem:\n"
"   asl.l   #2,d0\n"
"   lea     _tables+60(pc),a0\n"
"   adda.l  d0,a0\n"                        /* the list's current entry */
"   move.l  (a0),d0\n"
"   beq.s   9f\n"                           /* no current node: 0 */
"   movem.l d1-d3,-(sp)\n"
"   move.l  d0,d3\n"                        /* the node */
"   move.l  d0,a1\n"
"   move.l  (a1),d1\n"                      /* next */
"   move.l  4(a1),d2\n"                     /* prev */
"   bne.s   1f\n"
"   tst.l   d1\n"
"   beq.s   8f\n"                           /* the only node: kept, 0 */
"1: tst.l   10(a1)\n"                       /* fixed (#729): data at +10 */
"   beq.s   2f\n"
"   move.l  14(a1),d0\n"                    /* size */
"   move.l  10(a1),a1\n"
"   jsr     _blitz_tok+0x80000000+" BL_STR(TOK_globfree) "\n" /* keeps d1-d7/a0 */
"   move.l  d3,a1\n"
"   clr.l   10(a1)\n"
"   clr.l   14(a1)\n"
"2: tst.l   d2\n"
"   bne.s   3f\n"
"   move.l  d1,a1\n"                        /* the first node deleted */
"   clr.l   4(a1)\n"                        /* fixed (#728): was its next */
"   move.l  d1,-60(a0)\n"                   /* first */
"   move.l  d1,(a0)\n"                      /* current */
"   bra.s   5f\n"
"3: move.l  d2,a1\n"
"   move.l  d1,(a1)\n"                      /* prev->next = next */
"   bne.s   4f\n"
"   move.l  d2,-40(a0)\n"                   /* the last node deleted: last */
"   move.l  d2,(a0)\n"                      /* current = prev */
"   bra.s   5f\n"
"4: move.l  d1,a1\n"
"   move.l  d2,4(a1)\n"                     /* next->prev = prev */
"   move.l  d1,(a0)\n"                      /* current = next */
"5: move.l  d3,a1\n"
"   moveq   #18,d0\n"
"   jsr     _blitz_tok+0x80000000+" BL_STR(TOK_globfree) "\n" /* the node */
"   moveq   #-1,d0\n"
"6: movem.l (sp)+,d1-d3\n"                  /* keeps the flags of d0 */
"   rts\n"
"8: moveq   #0,d0\n"
"   bra.s   6b\n"
"9: rts\n"
);


/**
 * @brief AddFirstListItem list#: a new node in front of the first one, then the current one.
 *
 * Fixed (#733): without a first node (no list) 0, before anything is
 * allocated; it does not start a list (the manual: "0 indicates failure
 * (no list/no RAM)"; the original wrote the new node to address 0 and
 * left the last node 0).  Fixed (#724): the new node becomes the prev of
 * the old first node (the original wrote it into that node's next: the
 * list became a loop).  Fixed (#725): the result is -1, as the manual
 * says (the original returned list# * 4, 0 for list 0).  Fixed (#726):
 * prev, pad, data and size of the new node are cleared (the original
 * left them as the allocation, flags 0, left them).
 * @param list  d0: list# (0-4)
 * @return d0: BB_TRUE, BB_FALSE without a list or memory
 */
BB_BOOL BLITZ_ROUTINE c_addfirstitem(ULONG list BL_REG(d0))
{
    ULONG node;

    listnum = list << 2;
    if (!TAB(first))                    /* fixed (#733): was not checked */
        return BB_FALSE;
    node = globalloc(NODESIZE);
    if (!node)
        return BB_FALSE;
    nodeptr = node;
    _next = TAB(first);
    TAB(first) = nodeptr;
    NODE(_next)->prev = nodeptr;        /* fixed (#724): was its next */
    TAB(current) = nodeptr;
    NODE(nodeptr)->next = _next;
    NODE(nodeptr)->prev = 0;            /* fixed (#726): not cleared */
    NODE(nodeptr)->pad = 0;
    NODE(nodeptr)->data = 0;
    NODE(nodeptr)->size = 0;
    return BB_TRUE;                     /* fixed (#725): was list# * 4 */
}


/* the C entries: keep every one of d0/d1/a0/a1 that is not the result
   (NextListItem, GetListItem, AddListItem, AddLastListItem and
   DelListItem are the assembler entries above) */
BLITZ_THUNK(rilinkedlistlib_libinit, c_libinit, "d0-d1/a0-a1");
BLITZ_THUNK(rilinkedlistlib_libfinit, c_libfinit, "d1/a0-a1");
BLITZ_THUNK(_sizeoflistitem, c_sizeoflistitem, "d1/a0-a1");
BLITZ_THUNK(_addrlistitem, c_addrlistitem, "d1/a0-a1");
BLITZ_THUNK(_initlist, c_initlist, "d1/a0-a1");
BLITZ_THUNK(_setlistitem, c_setlistitem, "d1/a0-a1");
BLITZ_THUNK(_firstlistitem, c_firstlistitem, "d1/a0-a1");
BLITZ_THUNK(_lastlistitem, c_lastlistitem, "d1/a0-a1");
BLITZ_THUNK(_prevlistitem, c_prevlistitem, "d1/a0-a1");
BLITZ_THUNK(_addfirstitem, c_addfirstitem, "d1/a0-a1");

/* ------------------------------------------- error checks (debugger only) */

BLITZ_ERRCHK_MESSAGE(badlist, "List number must be 0 to 4"); /* fixed, #732 */

/**
 * @brief The error check of the commands with a list number (debugger only).
 *
 * Fixed (#732), not in the original (rilinkedlistlib had no error check
 * area): list# * 4 indexes the tables of five longs without a check, so
 * a list number outside 0..4 made the commands read and write the other
 * tables and the data behind them (the manual: "Do NOT use list numbers
 * of 5 or higher!").  The release code is unchanged (an invalid
 * argument).
 *
 * Errors: "List number must be 0 to 4".
 * @param list  d0: list#
 */
static void BLITZ_ERRCHK listnumchk_c(ULONG list BL_REG(d0))
{
    if (list > 4)
        BLITZ_RUNERR(badlist);
}

/* the thunk of the check function */
BLITZ_ERRCHK_THUNK(listnumchk, listnumchk_c, "d0-d1/a0-a1");
