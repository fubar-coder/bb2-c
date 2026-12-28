/*
 * clirun.h - a command-line run of the compiler (clirun.c): the job, and
 * the parts the hooks of TED's core (clihooks.c) and the programs'
 * command lines (climain.c) call.
 */
#ifndef CLIRUN_H
#define CLIRUN_H

#include <exec/types.h>

struct cmdline_job;
struct xtra_error;

/** @brief The job of the run, set by the program's command line before
 *         the compiler starts (cli_args); NULL: nothing to compile. */
extern struct cmdline_job *clijob;

/** @brief The program's name, for the messages before the job's source
 *         is known; set by cli_args. */
extern const char *cliname;

/**
 * @brief The program's command line (blitz2-compiler: compargs.c): parse
 *        it, print the usage and the messages of argument errors and set
 *        clijob.
 * @param argc  the number of arguments with the program's name (0: from
 *              the Workbench)
 * @param argv  the arguments
 * @return -1: compile clijob; else the return code of the run (usage,
 *         argument or set-up error)
 */
int cli_args(int argc, char **argv);

/**
 * @brief -w and -werr of the job change the warning sets of the
 *        source's setting (host_warnsets; clijob.c).
 */
void cli_warnsets(const struct cmdline_job *job, ULONG *enabled, ULONG *errors);

/**
 * @brief A warning of the compile (host_message; clijob.c): "SOURCE:
 *        warning: MSG (DETAIL) [NAME]" on the console ("SOURCE:LINE: ..."
 *        for a warning with a line, "INC:INCLINE: ..." inside an include
 *        the program places, cli_incplace), counted in the job.
 * @param inc      the include of a warning with a line (NULL: the source)
 * @param incline  its line
 */
void cli_warning(struct cmdline_job *job, UWORD w, const char *msg, const char *detail, WORD line,
                 const char *inc, ULONG incline);

/**
 * @brief An error of the compiler (host_message; clirun.c): during the
 *        compile the run keeps the first one and prints it with its place
 *        when the compile has returned; else (loading the libraries or the
 *        residents) it is a set-up error and printed at once.
 * @param msg  the text
 */
void cli_error(const char *msg);

struct include;

/**
 * @brief The program's host_incopen opened the include inc: its lines are
 *        counted from now on, for the place of a message inside it
 *        (cliinc.c; nothing without a job, up to 16 nested includes).
 * @param inc  the include
 */
void cli_incopen(struct include *inc);

/**
 * @brief The include inc (after cli_incopen) is text: the run tokenises
 *        it first (the job's tokfile) and readinc reads those lines; an
 *        error stops the compile (err).  Nothing without a job.
 * @param inc   the include
 * @param name  its file
 */
void cli_inctext(struct include *inc, const char *name);

/**
 * @brief The place of a message inside an include (cliinc.c): the
 *        innermost include that has a line read.
 * @param line  that line (from 1)
 * @return the include's name as the compiler opened it; NULL in the main
 *         source
 */
const char *cli_incplace(ULONG *line);

/**
 * @brief The place of a value that host_place gave for a place inside an
 *        include (cliinc.c), also when that include is closed.
 * @param place  the value, below -1
 * @param line   the include's line (from 1)
 * @return the include's name as the compiler opened it; NULL if there is no
 *         such place
 */
const char *cli_placed(WORD place, ULONG *line);

/** @brief The places of host_place are forgotten: a pass begins, or the
 *         compile is over. */
void cli_freeplaces(void);

/**
 * @brief The place of the compile's error into the job (errfile, errline).
 * @param name  the include
 * @param line  its line (from 1)
 */
void cli_errat(const char *name, ULONG line);

/** @brief A pass of the compile has ended (B2PHASE_END): the place of an
 *         error inside an include into the job (errfile, errline;
 *         cliinc.c). */
void cli_errplace(void);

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
