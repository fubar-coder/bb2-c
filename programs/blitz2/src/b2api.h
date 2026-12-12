/*
 * b2api.h - the calls a host program makes to the compiler library
 * (blitz2_core; design D1 and D1a of the change compiler-static-library).
 *
 * The host is the master (decision "Compiler instances: handle API and
 * TED as master now, context later", rounds/first-release/decisions.md):
 * its main creates the compiler, runs its editor and ends the compiler,
 * in the original order of blitz2.s begin (design D4):
 *
 *   b2_runonstack(fn, arg, fromcli)     fn on the compiler's stack:
 *     h = b2_create(stack)              the compiler's first allocations
 *     the editor's init                 the host's (where blitz2.s loads
 *                                       blitz2:ted)
 *     b2_load(h)                        the version requester, the
 *                                       libraries, the object buffers
 *     b2_ready(h, debugger)             the panic signal, whether
 *                                       defaultdbug may be loaded
 *     the editor's main loop            the host's, with b2_menu,
 *                                       b2_loadxtra, b2_savextra
 *     the editor's teardown             the host's
 *     b2_destroy(h)                     the compiler's cleanup
 *
 * The library shows nothing of its own and holds no UI (D-040): out of
 * memory is a status (B2_NOMEM) the calls return, the host decides what
 * to show.  The editor services the library still calls are in b2host.h
 * (until #1278).  One instance at a time: the instance is a static object
 * of the library (#1277 moves the compiler's globals into it).
 */
#ifndef BLITZ2_B2API_H
#define BLITZ2_B2API_H

#include <exec/types.h>
#include <dos/dos.h>

struct token;
struct editem;

/**
 * @brief Runs fn(arg) on a stack of the compiler's own if the stack of
 *        the start is too small for the compiler.
 *
 * The C expression evaluator recurses far deeper than blitz2.s (main.c,
 * COMPILERSTACK, Fixed #1080): when the stack of the start (the CLI
 * command's stack, or the process's from the Workbench) is smaller than
 * COMPILERSTACK, a stack of that size is allocated and fn runs on it
 * (glue.h stackcall); else fn runs on the stack of the start.  Sets the
 * limit of the stack check (stackcheck.h).  The editor runs on the same
 * stack; the stack size handed to the compiled programs is b2_create's.
 * Runs before b2_create, outside an instance.
 *
 * @param fn        the host's session (b2_create ... b2_destroy, the editor)
 * @param arg       fn's argument
 * @param fromcli   TRUE when started from the CLI (its stack is the
 *                  command's, cli_DefaultStack), FALSE from the Workbench
 * @return fn's result; RETURN_FAIL if the stack cannot be allocated (a
 *         notice on the console when started from the CLI)
 */
int b2_runonstack(int (*fn)(APTR), APTR arg, BOOL fromcli);

/** @brief A compiler instance (opaque; b2_create). */
struct b2;

/** @brief The status of a call: done, or out of memory on the way (the
 *         call did what it could, as blitz2-c does after the notice:
 *         the start goes on without what could not be allocated, a
 *         compile has ended at its error). */
typedef enum { B2_OK, B2_NOMEM } B2STATUS;

/**
 * @brief Creates the compiler instance: blitz2.s begin up to the macro
 *        buffer.
 *
 * The token count, the inline assembler's table, the requesters' images,
 * mathffp.library, the constant buffer, the macro buffer (stages fail0 to
 * fail2a); the stack size of the compiled programs.  Allocates nothing for
 * the instance itself (a static object), so the allocations of the start
 * are the original's in number and order.
 *
 * @param stack  the stack size of the compiled programs (asm stackfuck)
 * @return the instance; NULL if an allocation failed (what was allocated
 *         is released again; the program ends with -1 as blitz2.s's
 *         returncode) or an instance exists already
 */
struct b2 *b2_create(ULONG stack);

/**
 * @brief Loads the compiler's files after the host's editor init: the
 *        version requester, the library files, the object buffers
 *        (blitz2.s begin from `clr returncode` to makeiallox).
 *
 * The version requester stays open until b2_ready.
 *
 * @param h  the instance
 * @return B2_NOMEM if memory ran out (the start goes on without the
 *         library that could not be loaded, or without object buffers,
 *         which the first compile allocates again; #369, #1008): the host
 *         reports it now, where blitz2-c showed the notice
 */
B2STATUS b2_load(struct b2 *h);

/**
 * @brief Ends the start: the normal mouse pointer, the wait for the
 *        version requester's cancel, the panic signal, whether
 *        blitz2:defaultdbug may be loaded.
 *
 * blitz2:defaultdbug is not loaded here but at the first compile that
 * runs the program with the debugger, and kept from then on (change
 * acidlibs-on-demand, design D11).
 * @param h         the instance
 * @param debugger  blitz2:defaultdbug may be loaded (FALSE: a host that
 *                  only creates executables, blitz2-compiler; COMPILE/RUN
 *                  has no debugger then)
 */
void b2_ready(struct b2 *h, BOOL debugger);

/**
 * @brief Destroys the instance: blitz2.s begin's cleanup after the
 *        editor (from .skip to fail0), from the stage the start reached.
 *
 * The host's editor is torn down before (blitz2.s fail3 unloads the
 * editor in the middle of this cleanup; the editor's teardown is the
 * host's own).
 *
 * @param h  the instance (from b2_create)
 * @return the compiler's return code (asm returncode, blitz2.s:1285): 0
 *         after b2_load, -1 before
 */
WORD b2_destroy(struct b2 *h);

/**
 * @brief An item of the COMPILER menu: blitz2.s menu.
 *
 * @param h         the instance
 * @param item      the item, 0 to 9 (COMPILE AND RUN to LOAD DEBUG
 *                  MODULE, the order of b2_menus)
 * @param first     the editor's first line (a pseudo node whose next is
 *                  the first line of the source)
 * @param numlines  the number of lines of the source
 * @param menuret   the menu's return code (asm menuret): -1, or the line
 *                  of an error for the editor to show
 * @return B2_NOMEM if memory ran out during the item (a compile ended at
 *         the error "Out of Memory" - the line in menuret -, or object
 *         buffers or a library could not be allocated); no error
 *         requester was shown for it
 */
B2STATUS b2_menu(struct b2 *h, UWORD item, struct editem *first, UWORD numlines,
                 UWORD *menuret);

/**
 * @brief Loads the compiler's settings from an .xtra file (blitz2.s
 *        loadxtra): the options, the CLI argument, the library maxima,
 *        then the residents.
 * @param h   the instance
 * @param fh  the open .xtra file, at the compiler's part
 * @return B2_NOMEM if the object buffers, the macro buffer or a resident
 *         could not be allocated (#336, #1176)
 */
B2STATUS b2_loadxtra(struct b2 *h, BPTR fh);

/**
 * @brief Saves the compiler's settings into an .xtra file (blitz2.s
 *        savextra).
 * @param h   the instance
 * @param fh  the open .xtra file, at the compiler's part
 */
void b2_savextra(struct b2 *h, BPTR fh);

/**
 * @brief The first node of the token list of the program's mode
 *        (blitz2.s tokens), the libraries' name blocks behind it once
 *        b2_load has loaded them.
 * @param h  the instance
 * @return the first node
 */
struct token *b2_toklist(struct b2 *h);

/**
 * @brief The help text of a library token, read from its library file
 *        (change acidlibs-on-demand, design D6).
 *
 * The compiler keeps the headers of acidlibs and deflibs without their
 * help texts: the token list has the empty text for their tokens, and the
 * editor asks for it here when it shows a help text.  Opens and closes
 * the file itself; works after RELOAD ALL LIBS.  Shows nothing.
 *
 * @param h      the instance
 * @param token  the token (as in the token list's node)
 * @param buf    the text, with its NUL
 * @param size   the bytes of buf; a longer text is cut to size - 1
 * @return the length of the text in buf; 0: none - not a token of
 *         acidlibs or deflibs, no help text, or the file cannot be
 *         opened, has changed since the libraries were loaded, cannot be
 *         read, or memory ran out
 */
ULONG b2_helptext(struct b2 *h, UWORD token, char *buf, ULONG size);

/**
 * @brief Keep the help texts in the headers of acidlibs and deflibs (a
 *        test option of the headless editor, shared/edstub: the headers
 *        as in the file stay testable; change acidlibs-on-demand, design
 *        D5).
 *
 * Applies to every load of the libraries from then on (b2_load, RELOAD
 * ALL LIBS); the default is FALSE, the help texts left out.
 *
 * @param h     the instance
 * @param keep  TRUE: the headers as in the file
 */
void b2_keephelp(struct b2 *h, BOOL keep);

/**
 * @brief The COMPILER menu (blitz2.s:724 menus): "COMPILER", then per
 *        item its text, a 0 and its shortcut character; a 0 ends it.
 */
extern const char b2_menus[];

/**
 * @brief The four characters of the source the editor must know: colon,
 *        quote, label and remark (':', '"', '.', ';').
 */
extern const char b2_chars[4];

#endif
