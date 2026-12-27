/*
 * b2host.h - what the compiler library calls in the program that uses it
 * (the host); the other direction is b2api.h.  The host implements every
 * call here, the linker binds them; there is no table of functions.
 *
 * Two kinds of calls: an event tells the host what happens, a request asks
 * it for something the compiler goes on with.  The compiler shows nothing
 * and asks nobody itself (spec compiler/host-interface): the calls take and
 * give data (of the compiler's own only the node of an include, below), no
 * type of intuition.library, and the build refuses a library that refers to
 * intuition.library, graphics.library or a service of an editor
 * (cmake/check-core-ui.cmake).  Out of memory is no call but
 * the status B2_NOMEM (b2api.h, D-040).
 *
 * The implementations:
 *
 *   ted               programs/ted/src/host.c and compui/ (stopreq.c,
 *                     buffers.c), incmsg_ed.c
 *   tedstub-c         the headless editor, shared/edstub (services.c,
 *                     direct.c), incmsg_ed.c
 *   blitz2-compiler   the headless editor, compargs.c and cliinc.c (the
 *                     messages, the warnings and the includes)
 */
#ifndef BLITZ2_B2HOST_H
#define BLITZ2_B2HOST_H

#include <exec/types.h>

/* ================================================ the events */

/** @brief The kinds of host_message (B2MSG_KIND of its kind); the low byte
 *         of a warning's kind is its number (parse.h W_*, cmdline.h
 *         CMDLINE_W_*, which names it). */
enum {
    B2MSG_ERROR = 0x0000,               /**< an error: the compile, the
                                             evaluation or the load of the one
                                             file ends at it */
    B2MSG_WARNING = 0x0100,             /**< a warning: the call goes on */
    B2MSG_WARNERROR = 0x0200,           /**< a warning that is an error */
    B2MSG_KIND = 0xff00,                /**< the mask of the kind */
    B2MSG_NUMBER = 0x00ff               /**< the mask of the warning's number */
};

/**
 * @brief Event: an error or an enabled warning, when it occurs (blitz2.s:7641
 *        err: comdata+12).
 *
 * The compiler shows nothing itself.  An error comes behind its
 * B2PHASE_END, at which the host has closed its STOP window; a compile has at most one
 * and returns the same line in its menuret.  Warnings come only with the
 * setting of the source or of host_warnsets.  Out of memory is no
 * message but the status B2_NOMEM, and in direct mode the debugger shows
 * the text.
 *
 * @param kind    B2MSG_ERROR, B2MSG_WARNING or B2MSG_WARNERROR, the warning's
 *                number in the low byte of the last two
 * @param text    the message; of a warning without "Warning"
 * @param detail  more about a warning, for a host that has room for it, or
 *                NULL
 * @param line    the line of the source, from 0, -1: none (a warning or an
 *                error of loading the residents or an .xtra).  Inside an
 *                include the line of the INCLUDE, as in blitz2.s.  Below
 *                -1: a value of host_place
 */
void host_message(UWORD kind, const char *text, const char *detail, WORD line);

/** @brief The phases of host_phase. */
enum {
    /** The compiler works with files: the libraries at the start or when
        they are reloaded, the executable or the resident it writes. */
    B2PHASE_LOADING,
    /** A pass of a compile begins. */
    B2PHASE_PASS,
    /** The work is over: a pass has ended at its end, with STOP or with an
        error (host_message follows), or the work with files.  A
        compile of two passes ends twice.  At an error the includes are
        still open (host_incdone).  Also without a phase before it:
        every error ends whatever was going on, an error of b2_eval or of
        loading the residents too.  After the libraries of b2_load it does
        not come: the host ends the start itself. */
    B2PHASE_END
};

/**
 * @brief Event: what the compiler does from now on, for the mouse pointer
 *        (busy in the first two phases; blitz2.s:1490 pointeron, 1494
 *        sleepon).
 *
 * A host with a STOP window opens it at B2PHASE_PASS and closes it at
 * B2PHASE_END if it is open (blitz2.s openstopreq, endstop); it also clears
 * its stop variable at B2PHASE_PASS when a STOP behind the last statement of
 * the pass before is to count for that pass only.
 *
 * @param phase  B2PHASE_*
 */
void host_phase(UWORD phase);

/**
 * @brief Event: a cell of the progress bar of the compile changes (#980).
 * @param bar     0 for the main source, 1-3 for the include level
 * @param column  the cell, below the columns the host gave with the compile
 *                (b2api.h b2_compile) for an include; the bar of the main
 *                source grows over as many columns in all its lines
 */
void host_progress(UWORD bar, UWORD column);

/* ================================================ the requests */

/** @brief The answers of host_buffers. */
enum {
    B2BUFFERS_ENLARGE = 1,              /**< 150 % of the sizes, compile again */
    B2BUFFERS_FIT,                      /**< the sizes the pass measured,
                                             compile again */
    B2BUFFERS_GIVEUP                    /**< the compile ends, the sizes stay */
};

/**
 * @brief Request: the program does not fit the object buffers (blitz2.s:1972
 *        ff., the requester "Not Enough Object Memory Available!").
 *
 * In the middle of the compile, behind the B2PHASE_END of the pass that
 * measured the sizes; B2PHASE_PASS follows when it goes on.  It comes again
 * when the enlarged buffers are too small as well: a host without a user
 * answers B2BUFFERS_GIVEUP at some point.
 *
 * @return B2BUFFERS_*
 */
UWORD host_buffers(void);

/**
 * @brief Request: was it really a STOP (blitz2.s:2828 chkrealstop)?
 *
 * The compiler asks before a statement when it finds the stop variable of
 * the compile (b2api.h b2_compile) set: a host that sets it at every message of
 * its STOP window looks here whether it was the gadget.  At a false alarm
 * it clears the variable, before it looks, so that a STOP which comes
 * meanwhile sets it again.
 *
 * @return TRUE: the compile ends (B2PHASE_END follows); FALSE: it goes on
 */
BOOL host_stopped(void);

/**
 * @brief Request: tokenise a line in place, as the editor does with a line of
 *        the source (ted.s:2636 tokone).
 *
 * For a line of direct mode (b2api.h b2_direct); in the program's task.
 *
 * @param line  the text with its NUL
 */
void host_tokenise(UBYTE *line);

/**
 * @brief Request: may change the warnings of the source's setting, e.g. by
 *        a command line.
 *
 * Asked at every warning; a host without a setting of its own leaves both as
 * they are.
 *
 * @param enabled  the warnings reported, a bit per number (parse.h W_*)
 * @param errors   those that are errors; without effect for a disabled one
 */
void host_warnsets(ULONG *enabled, ULONG *errors);

/**
 * @brief Request: the place being compiled, for a message about it that comes
 *        later (a jump whose label stands further down).
 *
 * The compiler keeps the result as a line and gives it back as the line of
 * host_message.  The editor returns line; a host that places messages inside
 * an include returns a value of its own there, below -1.
 *
 * @param line  the line of the source, inside an include that of the INCLUDE
 * @return line, or the host's own value for the place
 */
WORD host_place(WORD line);

/* ---- the includes: the lines of an INCLUDE come from its file, unless the
   host has them.  The compiler's struct include (structs.h) names the
   include in all four calls; they nest, the last one opened is closed
   first.  A host without interest does nothing and returns FALSE. */
struct include;

/**
 * @brief Event: an include is open (blitz2.s:12818 doinc2), nothing read yet;
 *        its name is in namebuff.  It may end the compile with err (parse.h).
 */
void host_incopen(struct include *inc);

/**
 * @brief Request: up to len bytes of the include's tokenised lines into dst.
 * @param got  the bytes; 0 at the end, -1 for an error
 * @return FALSE: not given, the compiler reads the file
 */
BOOL host_incread(struct include *inc, UBYTE *dst, LONG len, LONG *got);

/** @brief Event: the compiler goes on with the next line of the include. */
void host_incline(struct include *inc);

/** @brief Event: the include is closed, at its end or after an error. */
void host_incdone(struct include *inc);

#endif
