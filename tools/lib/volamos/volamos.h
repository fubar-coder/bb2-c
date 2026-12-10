/*
 * volamos.h - compiles of the tests on the host under volamos, an
 * API-level AmigaOS runtime (an optional program found through PATH, like
 * Amiberry; README.md here).  The test runners (tests/corpus/runner) use it
 * for the tests that only compile (OpenSpec change volamos-compile-only):
 * each compile of a staged volume is one volamos call, which does what the
 * AmigaDOS script of an emulator session does (the assigns as -a, the
 * volume CORPUS: as -V, Stack as --stack, the redirection, rc=N behind the
 * output from the exit status; with coverage also the volume TEST: as a
 * second -V, where the coverage build's compilers write TEST:cov).
 *
 * Whether volamos is used (volamos_check): not when the environment
 * variable BB2C_VOLAMOS is "0", not when no executable volamos is in PATH,
 * not when its version (the first X.Y.Z of the first line of
 * `volamos --version`, 0.25.0 prints "volamos 0.25.0") is below
 * VOLAMOS_VERSION_MIN or unreadable, not when the port's mathffp.library
 * (tools/mathffplib) is not in its directory (VOLAMOS_LIBS_DIR, the
 * build's).  There is no upper bound: a newer release is used as it is.
 * Every call loads that library in place of volamos' built-in mathffp
 * (--libs-dir), so that the compiler's Float arithmetic gives the ROM's
 * results as in the emulator.
 *
 * How a call ends (volamos_poll):
 *   exit 0 to 96, 99 to 255  VOLAMOS_DONE, the compiler's return code;
 *                            "rc=N\n" is appended to the output file
 *   exit 97                  VOLAMOS_TIMEOUT (--timeout, an emulator
 *                            session's timeout)
 *   exit 98, a signal, a     VOLAMOS_FAILED: the caller compiles in the
 *   failed start             emulator instead; volamos' messages stay in
 *                            the log file
 *   still running at the     VOLAMOS_SLOW: killed by the caller's own
 *   call's host_limit        limit (below --timeout); the caller compiles
 *                            in the emulator instead
 * Every call runs with --no-config and --volumes-dir inside the run
 * directory: the user's ~/.volamos and ~/.volamos.d are neither read nor
 * written.
 */
#ifndef VOLAMOS_H
#define VOLAMOS_H

#include <stddef.h>
#include <sys/types.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The lowest version of volamos used (inclusive); no upper bound. */
#define VOLAMOS_VERSION_MIN_MAJOR 0
#define VOLAMOS_VERSION_MIN_MINOR 25
#define VOLAMOS_VERSION_MIN_PATCH 0
#define VOLAMOS_VERSION_MIN "0.25.0"

/** @brief The file of the port's mathffp.library in the library directory. */
#define VOLAMOS_MATHFFP "mathffp.library"

/** @brief The environment variable that turns the host compiles off ("0"). */
#define VOLAMOS_ENV "BB2C_VOLAMOS"

/** @brief Exit statuses of volamos itself. */
#define VOLAMOS_EXIT_TIMEOUT 97
#define VOLAMOS_EXIT_FAILED 98

/** @brief What volamos_check found. */
struct volamos_probe {
    int usable;                 /* 1: compile under volamos */
    char path[1024];            /* the program (usable) */
    char version[32];           /* "X.Y.Z" as read, "" = none */
    char libs_dir[1024];        /* the directory of the port's mathffp.library
                                   (usable: --libs-dir of every call) */
    char why[300];              /* not usable: the reason, one line without
                                   newline ("BB2C_VOLAMOS=0", "no volamos in
                                   PATH", "volamos 0.24.1 below 0.25.0",
                                   "volamos version unreadable: ...", "no
                                   mathffp.library of the port in DIR ...") */
};

/**
 * @brief Parse the first X.Y.Z of the first line of text.
 * @param v  out: major, minor, patch
 * @return 0 = found, -1 = none (or a part beyond 99999)
 */
int volamos_version_parse(const char *text, unsigned v[3]);

/** @brief Whether version v is at or above VOLAMOS_VERSION_MIN. */
int volamos_version_ok(const unsigned v[3]);

/**
 * @brief Look for volamos: BB2C_VOLAMOS, PATH, the version (it runs
 *        `volamos --version`), the port's mathffp.library.  Not cached:
 *        volamos_available is.
 * @param path_env  the PATH to search (NULL: the environment's)
 * @param libs_dir  the directory of the port's mathffp.library (NULL: the
 *                  build's, VOLAMOS_LIBS_DIR; "" when the host side was
 *                  built without an m68k build)
 */
void volamos_check(struct volamos_probe *p, const char *path_env, const char *libs_dir);

/**
 * @brief volamos_check once per process (the environment's PATH); the
 *        later calls give the same result.
 */
const struct volamos_probe *volamos_available(void);

/** @brief One volamos call: a compile of a staged volume. */
struct volamos_call {
    const char *volamos;        /* the program (volamos_probe.path) */
    const char *sys_dir;        /* --volumes-dir (created by volamos) */
    const char *volume;         /* the volume NAME (without colon) */
    const char *volume_dir;     /* its host directory */
    const char *test_dir;       /* the host directory of a second volume TEST:
                                   (after the first, which stays the default
                                   cwd), NULL: none; the coverage build's
                                   compilers write their .cov there */
    const char *libs_dir;       /* --libs-dir (volamos_probe.libs_dir), NULL: none */
    const char *const *assigns; /* "NAME:TARGET", -a each */
    size_t nassigns;
    const char *cwd;            /* --cwd, NULL: volamos' default (the volume) */
    unsigned stack;             /* --stack */
    unsigned timeout;           /* --timeout (seconds) */
    unsigned host_limit;        /* seconds after which the call is killed
                                   (VOLAMOS_SLOW), 0 = none; only below
                                   timeout */
    const char *program;        /* the host path of the compiler */
    const char *const *args;    /* its arguments */
    size_t nargs;
    const char *out;            /* its standard output (written anew) */
    const char *log;            /* volamos' standard error (written anew) */
};

/**
 * @brief The argument list of a call (argv[0] is c->volamos):
 *        --no-config --volumes-dir SYS [--libs-dir LIBS] -V VOLUME:DIR
 *        [-V TEST:TESTDIR] [-a ASSIGN]...
 *        [--cwd CWD] --stack N --timeout T PROGRAM [ARG]...
 * @return malloc'd and NULL-terminated, the strings malloc'd
 *         (volamos_argv_free); NULL = out of memory
 */
char **volamos_argv(const struct volamos_call *c);
void volamos_argv_free(char **argv);

/** @brief How a call ended. */
enum volamos_end { VOLAMOS_DONE, VOLAMOS_TIMEOUT, VOLAMOS_FAILED, VOLAMOS_SLOW };

/** @brief Seconds past --timeout after which a call that has not ended is
           killed (VOLAMOS_FAILED): volamos ends itself at its limit. */
#define VOLAMOS_KILL_GRACE 30

/** @brief A running call. */
struct volamos_proc {
    pid_t pid;                  /* 0: not running */
    struct timespec t0;
    unsigned timeout;           /* the call's --timeout */
    unsigned host_limit;        /* the call's host_limit (0 = none) */
    char *out;                  /* the output file (rc=N is appended) */
};

/** @brief The end of a call. */
struct volamos_result {
    enum volamos_end end;
    int rc;                     /* VOLAMOS_DONE: the compiler's return code */
    double seconds;             /* wall time from the start */
    char why[200];              /* VOLAMOS_FAILED: "exit 98", "signal 9",
                                   "cannot start: ...", VOLAMOS_SLOW:
                                   "longer than the host limit of N s",
                                   one line */
};

/**
 * @brief Start a call.
 * @return 0 = started, -1 = not (r filled: VOLAMOS_FAILED and why)
 */
int volamos_start(const struct volamos_call *c, struct volamos_proc *p, struct volamos_result *r);

/**
 * @brief Whether the call has ended, without waiting.
 * @param wait  1: wait for its end
 * @return 1 = ended (r filled, p freed), 0 = still running
 */
int volamos_poll(struct volamos_proc *p, int wait, struct volamos_result *r);

/** @brief volamos_start and volamos_poll with wait: the end in r. */
void volamos_run(const struct volamos_call *c, struct volamos_result *r);

/** @brief The name of an end: "done", "timeout", "failed", "slow". */
const char *volamos_end_name(enum volamos_end e);

/**
 * @name Host slots
 * The host compiles of all runners of the machine share a number of slots,
 * as the emulator sessions do theirs (amiga_emulation.h, the same flock
 * mechanism, amiga_emulation_slot, in a directory of their own): a call
 * starts only with a slot, so that ctest -j does not run more volamos
 * calls at once than the machine has room for beside its emulator
 * sessions.  The wait for a slot is the @stat line's wait.
 * @{
 */
/** @brief The environment variable with the number of host slots (0 = no limit). */
#define VOLAMOS_MAX_ENV "BB2C_VOLAMOS_MAX"
/** @brief The number of host slots without VOLAMOS_MAX_ENV and without a file max
           (measured, tools/lib/volamos/README.md, "Host slots"). */
#define VOLAMOS_SLOTS_DEFAULT 4u

/** @brief The slot directory: $XDG_RUNTIME_DIR/volamos-slots, else
           /tmp/volamos-slots-UID (malloc'd; NULL = out of memory). */
char *volamos_slot_dir(void);

/**
 * @brief The number of host slots: $BB2C_VOLAMOS_MAX if set (0 = no limit),
 *        else the number in dir/max (1 to 64, blanks around it), else
 *        VOLAMOS_SLOTS_DEFAULT.
 */
unsigned volamos_slot_max(const char *dir);

/**
 * @brief Take a host slot of dir (volamos_slot_max of it).
 * @param wait    1: wait for a free one; 0: -1 with errno EAGAIN if none is free
 * @param waited  out: the seconds it waited
 * @return the locked descriptor (close() frees the slot), -1 = none
 */
int volamos_slot_take(const char *dir, int wait, double *waited);
/** @} */

#ifdef __cplusplus
}
#endif

#endif
