/*
 * clirun.h - a command-line run of the compiler (clirun.c): the job, and
 * the parts the hooks of TED's core (clihooks.c) and the programs'
 * command lines (climain.c) call.
 */
#ifndef CLIRUN_H
#define CLIRUN_H

#include <exec/types.h>

struct ab3job;
struct xtra_error;

/** @brief The job of the run, set by the program's command line before
 *         the compiler starts (cli_args); NULL: nothing to compile. */
extern struct ab3job *clijob;

/** @brief The program's name, for the messages before the job's source
 *         is known; set by cli_args. */
extern const char *cliname;

/**
 * @brief The program's command line (blitz2-compiler: compargs.c,
 *        blitz2-ab3: ab3main.c): parse it, print the usage and the
 *        messages of argument errors, decide the mode and set clijob.
 * @param argc  the number of arguments with the program's name (0: from
 *              the Workbench)
 * @param argv  the arguments
 * @return -1: compile clijob; else the return code of the run (usage,
 *         argument or set-up error)
 */
int cli_args(int argc, char **argv);

/**
 * @brief -w and -werr of the job change the warning sets of the
 *        source's setting (ext_warnsets; clijob.c).
 */
void cli_warnsets(const struct ab3job *job, ULONG *enabled, ULONG *errors);

/**
 * @brief A warning of the compile (ext_warning; clijob.c): "SOURCE:
 *        warning: MSG (DETAIL) [NAME]" on the console ("SOURCE:LINE: ..."
 *        for a warning with a line, "INC:INCLINE: ..." inside an include
 *        the program places), counted in the job; a warning that is an
 *        error is only counted (the run prints the error that follows).
 * @param inc      the include of a warning with a line (NULL: the source)
 * @param incline  its line
 * @return TRUE if printed
 */
BOOL cli_warning(struct ab3job *job, UWORD w, const char *msg, const char *detail, WORD line,
                 BOOL error, const char *inc, ULONG incline);

/** @brief Load blitz2:defaultdbug at the start (b2_ready): the program's
 *         choice (compargs.c, ab3main.c). */
extern const BOOL cli_debugger;

/**
 * @brief The job cannot go on: print "FILE: why" (FILE = the file being
 *        worked on), return code 20, back to the compiler (edstub_abort).
 * @param why  the reason
 */
void cli_fatal(const char *why) __attribute__((noreturn));

/**
 * @brief TED's error requester while a file is loaded (error1/error2 of
 *        the core): print "FILE: msg" and remember that loading failed.
 * @param msg  the message
 */
void cli_loaderror(const char *msg);

/**
 * @brief "FILE: msg" on the console (FILE: the file worked on, before the
 *        job the program's name).
 * @param msg  the message
 */
void cli_report(const char *msg);

/**
 * @brief Text on the console (Output(), nothing without one).
 * @param s  the text
 */
void cli_say(const char *s);

/**
 * @brief An error of shared/xtra on the console: "FILE[:LINE]: MESSAGE".
 * @param file  the file the error is about
 * @param e     the error
 */
void cli_xtraerror(const char *file, const struct xtra_error *e);

/**
 * @brief A whole file in AllocMem(*len + 1) memory.
 * @param name  the file
 * @param len   its length; 0 if it cannot be opened, -1 if not read
 * @return the bytes, NULL if not opened or read
 */
UBYTE *cli_readfile(const char *name, LONG *len);

/**
 * @brief Free a buffer of cli_readfile.
 * @param buf  the buffer (NULL: nothing)
 * @param len  its length
 */
void cli_freefile(UBYTE *buf, LONG len);

#endif
