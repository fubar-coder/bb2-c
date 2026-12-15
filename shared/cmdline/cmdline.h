/*
 * cmdline.h - a compile from the shell with blitz2-compiler (spec
 * compiler/command-line-compiler): the command line, modelled on
 * AmiBlitz3's CLI mode, and the job of the run.
 *
 *   blitz2-compiler -s SOURCE -e EXE [-r] [-w LIST] [-werr LIST]
 *
 * blitz2-compiler parses its arguments with cmdline_parse; the run on
 * its headless editor (programs/blitz2/src/clirun.c) loads and compiles
 * the source and leaves its return code in the job.  The job is plain
 * data (the host tests parse into it too).
 *
 * Shared code like shared/xtra: every user compiles cmdline.c itself (the
 * host tests in tools/lib/cmdline, blitz2-compiler).  C99 on the
 * freestanding headers: no libc, no writable static data.
 */
#ifndef CMDLINE_H
#define CMDLINE_H

#include <stddef.h>
#include <stdint.h>
#include "warnlist.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes of a file name in the job (with its 0). */
#define CMDLINE_PATHLEN 256

/** @brief The return codes of a command line run (design D6): those of
 *         the NDK's dos/dos.h (clirun.c checks that they agree; the host
 *         has no dos/dos.h). */
enum cmdline_rc {
    CMDLINE_RC_OK = 0,           /* RETURN_OK: compiled without warnings
                                   (or -h) */
    CMDLINE_RC_WARN = 5,         /* RETURN_WARN: compiled with warnings */
    CMDLINE_RC_ERROR = 10,       /* RETURN_ERROR: compile error, or a
                                   warning that is an error */
    CMDLINE_RC_FAIL = 20         /* RETURN_FAIL: argument or setup error */
};

/**
 * @brief The compiler's warnings (change compiler-warnings, design D1):
 *        their numbers, bit n of a warning set, in the order of
 *        warnlist.h.  The compiler core has the same numbers in parse.h
 *        (W_*, from the same list).
 */
enum cmdline_warning {
#define CMDLINE_W_ENTRY(id, name) CMDLINE_W_##id,
    WARNLIST(CMDLINE_W_ENTRY)
#undef CMDLINE_W_ENTRY
    CMDLINE_W_COUNT
};
/** @brief The set of all warnings. */
#define CMDLINE_W_ALL ((uint32_t)((1UL << CMDLINE_W_COUNT) - 1))

/** @brief The names of the warnings by number (-w, -werr and the console
 *         line), CMDLINE_W_COUNT entries and a NULL. */
extern const char *const cmdline_warnings[];

/**
 * @brief The job of a command line run.
 *
 * Filled by cmdline_parse (release_exe, source, exe, the warning
 * lists), by blitz2-compiler (the error's place, warnerrs, warnings) and by
 * the run (started, result, tokfile).
 */
struct cmdline_job {
    uint8_t release_exe;        /* -r: no runtime error checking, no
                                   debugger, no debug information */
    uint8_t started;            /* the run ran the job */
    uint8_t result;             /* enum cmdline_rc, set by the run */
    uint8_t pad;
    /* the run's service for a text include, set by the run: the lines of
       the include name as the editor loads them (TED's readline:
       tokenised with the program's token list), each ending in its 0, in
       AllocMem(*len + 1, MEMF_PUBLIC) memory the caller frees; *len their
       length; NULL: the file cannot be read (reported) */
    unsigned char *(*tokfile)(const char *name, unsigned long *len);
    char source[CMDLINE_PATHLEN];        /* -s */
    char exe[CMDLINE_PATHLEN];           /* -e */
    /* the place of a compile error inside an include (task 3.6): the run
       clears errset before the compile; blitz2-compiler places the first
       error (errset = 1): errline > 0 - line errline of the include
       errfile (the innermost one that has a line read), 0 - the
       compiler's line of the source */
    uint8_t errset;
    uint8_t pad2[3];
    uint32_t errline;
    char errfile[CMDLINE_PATHLEN];
    /* -w and -werr (design D4): the lists, left to right, as changes of
       the source's setting: set = (set & keep) | add, for the enabled
       warnings (warn_*) and the ones that are errors (werr_*); without
       the option keep = CMDLINE_W_ALL, add = 0 */
    uint32_t warn_keep, warn_add;
    uint32_t werr_keep, werr_add;
    /* the warnings that became errors (blitz2-compiler, msg_warning): the
       run ends with CMDLINE_RC_ERROR when they were all its set-up errors */
    uint8_t warnerrs;
    /* the warnings printed (blitz2-compiler, msg_warning; at most 255): a
       compile without errors ends with CMDLINE_RC_WARN */
    uint8_t warnings;
    uint8_t pad3[2];
};

/**
 * @brief The return code at the end of a compile (design D6 of the change
 *        compiler-warnings), what the run leaves in the job.
 *
 * A set-up error (an error the compiler reports outside the compile, e.g.
 * BB2 mode's start-up lookup of memlib without deflibs: "Library not
 * Found : $FFFA") gives CMDLINE_RC_FAIL, unless all of them were warnings
 * that are errors (CMDLINE_RC_ERROR); a compile error CMDLINE_RC_ERROR; no
 * executable written CMDLINE_RC_FAIL; otherwise CMDLINE_RC_WARN after a warning, else
 * CMDLINE_RC_OK.
 *
 * @param job        the job (warnerrs, warnings)
 * @param setuperrs  the set-up errors (0: the compile ran)
 * @param compileerr nonzero: the compile ended with an error
 * @param written    nonzero: the executable was written
 * @return an enum cmdline_rc
 */
static inline int cmdline_rc(const struct cmdline_job *job, int setuperrs, int compileerr, int written)
{
    if (setuperrs)
        return setuperrs == job->warnerrs ? CMDLINE_RC_ERROR : CMDLINE_RC_FAIL;
    if (compileerr)
        return CMDLINE_RC_ERROR;
    if (!written)
        return CMDLINE_RC_FAIL;
    return job->warnings ? CMDLINE_RC_WARN : CMDLINE_RC_OK;
}

/** @brief What cmdline_parse found. */
enum cmdline_result {
    CMDLINE_EDITOR,             /* no option: start the editor as blitz2 */
    CMDLINE_COMPILE,            /* the job is filled: compile it */
    CMDLINE_HELP,               /* -h: print the usage, return code 0 */
    CMDLINE_UNSUPPORTED,        /* an option of AmiBlitz3 this change does
                                   not support: print the message, 20 */
    CMDLINE_FAIL                /* an argument error: print the message and
                                   the usage, 20 */
};

/** @brief The usage of blitz2-compiler (several lines, each ending in
 *         LF). */
extern const char cmdline_usage[];

/**
 * @brief Parse the command line of blitz2-compiler (spec
 *        compiler/command-line-compiler).
 *
 * argv[1..argc) as libnix (or a shell) splits them.  Without an argument
 * that starts with '-' the result is CMDLINE_EDITOR (no source given).
 * Options, in any case, AmiBlitz3's spelling: -s/-source FILE, -e/-exe
 * FILE, -r/-release, -w/-werr LIST (this repository's), -h/-help.  A LIST
 * is comma-separated items all, none, NAME, -NAME (cmdline_warnings),
 * applied left to right; several -w (-werr) are applied in order.  The
 * other options of AmiBlitz3's CLI mode (-d/-debug, -run, -dump, -setcom,
 * -setdbg, -strbufsize, -stacksize, -maxerrors, -1/-1pass, -dform, -PED,
 * -save, -v/-verbose) are refused (CMDLINE_UNSUPPORTED, "option -d is not
 * supported by blitz2-compiler"); any other option is unknown
 * (CMDLINE_FAIL).  The first problem decides; -h before it gives
 * CMDLINE_HELP.  Given twice, the last value counts (the lists: both are
 * applied).  An unknown warning name or an empty item is CMDLINE_FAIL.
 *
 * @param argc  the number of arguments with the program's name
 * @param argv  the arguments; argv[0] is the program's name
 * @param job   the job: initialised (defaults) and filled
 * @param msg   the message for CMDLINE_UNSUPPORTED and CMDLINE_FAIL (one
 *              line without LF; "" otherwise)
 * @param cap   the size of msg in bytes (> 0)
 * @return an enum cmdline_result
 */
int cmdline_parse(int argc, char *const argv[], struct cmdline_job *job, char *msg, size_t cap);

#ifdef __cplusplus
}
#endif

#endif
