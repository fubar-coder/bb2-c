/*
 * b2api.h - the calls a host program makes to the compiler library
 * (blitz2_core; design D1 of the change compiler-static-library).
 *
 * A host program (ted, TED with the compiler; blitz2 with the editor
 * loaded through comdata, comhost.c; the programs on the headless editor
 * of shared/edstub) runs the compiler session in this order:
 *
 *   b2_runonstack(fn, arg, fromcli)     fn on the compiler's stack:
 *     b2_start(stack, debugger)         the compiler's start; calls the
 *                                       host's ed_init (b2host.h)
 *     the editor's main loop            the host's, with b2_menu,
 *                                       b2_loadxtra, b2_savextra
 *     b2_end()                          the cleanup; calls ed_exit
 *
 * The editor services the library calls back are in b2host.h.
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
 * stack; the stack size handed to the compiled programs is b2_start's.
 *
 * @param fn        the host's session (b2_start, the editor, b2_end)
 * @param arg       fn's argument
 * @param fromcli   TRUE when started from the CLI (its stack is the
 *                  command's, cli_DefaultStack), FALSE from the Workbench
 * @return fn's result; RETURN_FAIL if the stack cannot be allocated (a
 *         notice on the console when started from the CLI)
 */
int b2_runonstack(int (*fn)(APTR), APTR arg, BOOL fromcli);

/**
 * @brief Starts the compiler session: blitz2.s begin up to the editor's
 *        main loop.
 *
 * In the original order: the compiler's first allocations (the requesters'
 * images, mathffp.library, the constant buffer, the macro buffer), the
 * editor (the host's ed_init, where blitz2.s loads blitz2:ted), the
 * version requester, the library files, the object buffers, the panic
 * signal and blitz2:defaultdbug.
 *
 * @param stack     the stack size of the compiled programs (asm stackfuck)
 * @param debugger  load blitz2:defaultdbug (FALSE: a host that only
 *                  creates executables, blitz2-compiler; COMPILE/RUN has
 *                  no debugger then)
 * @return TRUE: the host runs the editor's main loop now; FALSE: the start
 *         failed.  b2_end follows in either case.
 */
BOOL b2_start(ULONG stack, BOOL debugger);

/**
 * @brief Ends the compiler session: blitz2.s begin's cleanup after the
 *        editor's main loop (or after a failed b2_start).
 *
 * Releases what b2_start got, from where it came, in the original order;
 * calls the host's ed_exit where blitz2.s unloads the editor.
 *
 * @return the compiler's return code (asm returncode, blitz2.s:1285): 0
 *         after a start that reached the editor, -1 otherwise
 */
WORD b2_end(void);

/**
 * @brief An item of the COMPILER menu: blitz2.s menu.
 *
 * @param item      the item, 0 to 9 (COMPILE AND RUN to LOAD DEBUG
 *                  MODULE, the order of b2_menus)
 * @param first     the editor's first line (a pseudo node whose next is
 *                  the first line of the source)
 * @param numlines  the number of lines of the source
 * @return the menu's return code (asm menuret): -1, or the line of an
 *         error for the editor to show
 */
UWORD b2_menu(UWORD item, struct editem *first, UWORD numlines);

/**
 * @brief Loads the compiler's settings from an .xtra file (blitz2.s
 *        loadxtra): the options, the CLI argument, the library maxima,
 *        then the residents.
 * @param fh  the open .xtra file, at the compiler's part
 */
void b2_loadxtra(BPTR fh);

/**
 * @brief Saves the compiler's settings into an .xtra file (blitz2.s
 *        savextra).
 * @param fh  the open .xtra file, at the compiler's part
 */
void b2_savextra(BPTR fh);

/**
 * @brief The first node of the token list of the program's mode
 *        (blitz2.s tokens), the libraries' name blocks behind it once
 *        b2_start has loaded them.
 * @return the first node
 */
struct token *b2_toklist(void);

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
