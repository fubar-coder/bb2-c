/*
 * bugorig.h - the verdict of a bug-orig test (tests/README.md, "bug-orig tests"): a program
 * that triggers a bug of the original, compiled and run by the original
 * blitz2 1.95 (the reference) and by the port; the expectation is the
 * *correct* behaviour.
 *
 * Observation: what one configuration showed, as sections
 *   [session]  done | timeout | halt | crash | exited early | failed
 *              (the emulator session: a hang of the compiler or the
 *              program ends in timeout, a crash that halts the emulated
 *              CPU in halt, one the crash check sees (an untrapped
 *              exception, a dead-end alert) in crash)
 *   [compile]  the result of the job: ok | error LINE MESSAGE |
 *              failed REASON | none (no RESULT line: the compiler did not
 *              get that far)
 *   [run]      what the program wrote, with rc=N (empty: not run)
 *   [blitz2]   what the compiler (and a wrapper, `wrap=`) wrote besides
 *              the session log, with rc=N
 *   [log]      the session log of tedstub (RESULT without the size, the
 *              version of the version requester as N.NN: the reference
 *              is 1.95, the port 2.10)
 * Recorded observation of the original (NAME.orig): the sections of the
 * reference configuration exactly as bugorig_observe made them, the same
 * format, and an optional first line "# NOTE" (which original it was); a
 * line that varies from run to run for a reason outside the tested
 * behaviour is a wildcard line (`*` at the end, `...`) directly behind a
 * comment line "# varies: REASON" (tools/lib/bugorigcmp; a wildcard line
 * without it is an error, bugorig_load_orig).  The target bug-orig-record
 * writes it (corpus.h record=write and results bug-orig-accept); the
 * normal run judges against it and starts no reference session.
 * Expectation (NAME.expect): the sections that matter, same format; a
 * line ending in `*` matches every line that begins with the text before
 * it, a line `...` any number of lines (also none).  [session] not given
 * means `done`.
 *
 * Verdict per configuration (only the sections of the expectation count):
 *   BROKEN      the reference shows the expected behaviour: the original
 *               does not have the bug (or the expectation describes the
 *               buggy behaviour) - not a valid bug-orig test
 *   FIXED       the configuration shows the expected behaviour
 *   REPRODUCED  it shows what the reference shows (the bug, on purpose)
 *   DIFFERS     neither: the port does not reproduce the original
 * A test is valid if the reference does not match the expectation; it
 * passes when every configuration is FIXED.
 * A fixed test (corpus.h fixed=NNN, the header `; @fixed-orig #NNN`: the bug is
 * fixed in the port, issue NNN) has no reference: a configuration is
 * FIXED (it matches the expectation) or
 *   REGRESSED   it does not: the fix is undone (REPRODUCED, DIFFERS and
 *               BROKEN need the reference and cannot occur)
 * An expect test (corpus.h regression=on: an extension of blitz2, a port
 * regression test) is judged the same way, without a reference.
 */
#ifndef BUGORIG_H
#define BUGORIG_H

#include <stddef.h>
#include "util.h"

enum bugorig_verdict {
    BUGORIG_FIXED, BUGORIG_REPRODUCED, BUGORIG_DIFFERS, BUGORIG_BROKEN, BUGORIG_REGRESSED
};

struct bugorig_section {
    char *name;
    char *text;                 /* lines, each ending in \n */
};

struct bugorig_obs {
    struct bugorig_section *sec;
    size_t n;
};

/* the raw outputs of one configuration (NULL = file missing) */
struct bugorig_outputs {
    const char *session;        /* amiga_emulation_status_name */
    const char *log;            /* session.log */
    const char *blitz2;         /* blitz2.out */
    const char *run;            /* NAME.run */
    const char *job;            /* the job's id in the log, e.g. j000 */
};

/* parses an expectation (or an observation); 0 = ok, -1 = error (err).
   Section names: session, compile, run, blitz2, log; each at most once,
   at least one */
int bugorig_parse(const char *text, struct bugorig_obs *o, char *err, size_t errlen);
void bugorig_free(struct bugorig_obs *o);

/* the observation of one configuration; 0 = ok, -1 = out of memory */
int bugorig_observe(const struct bugorig_outputs *out, struct bugorig_obs *o);

/* the compile result of job in a tedstub log (NULL: none): "ok", "error
   LINE MESSAGE", another RESULT ("failed REASON"), "none" without its
   RESULT line; malloc'd, NULL = out of memory */
char *bugorig_compile(const char *log, const char *job);

/* a step of a tedstub log whose block bugorig_block cuts */
struct bugorig_step {
    const char *job;            /* its ID in the log (j000, j001, b001, r001) */
    const char *name;           /* NULL, or the name written in place of the
                                   ID (a data source: its file) */
    const char *path;           /* NULL, or a path written as ph (a data
                                   source: its staged source) */
    const char *ph;
};

/* the block of the step s->job in a tedstub log (change named-compile-jobs,
   design D2): a line KEYWORD<TAB>ID... (JOB, XTRA, XTRAERR, WARNING, RESULT, MENU,
   POINTER, OPENIO, PANIC, CLOSEIO, CONSOLE, OUTPUT, REQUESTERS, PROGRESS,
   STRIPE, GUARD, CLI, HELP, API) belongs to the step ID; a line without an ID to the step of
   the next ID line, but before a JOB line (a job begins with it; a menu
   item's requesters precede its MENU line) to the step of the previous ID
   line; lines before the first ID line of a session to its first step, the
   lines behind its last ID line to that step; BATCH lines and the lines
   outside a session (the version requester's before BATCH start) to none.
   The block: the lines of the step in log order (also of a later session)
   up to its last line that carries its ID, each as in [log] (the size of
   RESULT ID ok removed, the version as N.NN), its ID field written as
   s->name and s->path as s->ph if they are given.
   malloc'd ("" no line), NULL = out of memory */
char *bugorig_block(const char *log, const struct bugorig_step *s);

/* the text of section NAME of o (NULL = not there) */
const char *bugorig_get(const struct bugorig_obs *o, const char *name);

/* does o match the expectation e (wildcards, [session] default done) */
int bugorig_matches(const struct bugorig_obs *e, const struct bugorig_obs *o);

/* the verdict for a configuration; the differing sections go to why
   (may be NULL).  ref NULL: a fixed test or an expect test (no
   reference), FIXED or REGRESSED */
enum bugorig_verdict bugorig_judge(const struct bugorig_obs *e, const struct bugorig_obs *ref,
                                   const struct bugorig_obs *o, struct text *why);

const char *bugorig_verdict_name(enum bugorig_verdict v);

/* a recorded original (NAME.orig, text; path in messages): the rule of its
   wildcard lines checked ("# varies: REASON" before each), those lines
   removed, the rest parsed; 0 = ok, -1 = error (err: "PATH:LINE: TEXT") */
int bugorig_load_orig(const char *text, const char *path, struct bugorig_obs *o, char *err,
                      size_t errlen);

/* the file text of an observation (NAME.orig): an optional note as the
   first line (a comment), then the sections as bugorig_parse reads them.
   0 = ok (t is malloc'd), -1 = error (err): out of memory, or the text
   would not read back as the observation (a line of output that looks like
   a section header) */
int bugorig_format(const struct bugorig_obs *o, const char *note, struct text *t, char *err,
                   size_t errlen);

#endif
