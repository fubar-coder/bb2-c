/*
 * tedab run, tedab lint - the TED A/B tests in Amiberry (bb2
 * ted-c/tools/tedab.py), see tedab.h for the test scripts.
 *
 *   tedab run PASSFILE    run the tests, report
 *   tedab lint PASSFILE   only check the scripts and their sources
 *
 * The body of both (tedab_start, run.h); the subcommands are declared in
 * cmd_run.cpp.
 *
 * The pass file (written by CMake), lines KEY=VALUE, '#' comments:
 *   work=DIR           work directory: every run works in a directory of
 *                      its own below it, DIR/run-XXXXXX (runwork.h; two
 *                      runs of the pass at the same time are independent);
 *                      a run that passes leaves nothing, a run with another
 *                      exit status than 0 prints its directory (it stays
 *                      until a later run of the pass replaces it); what
 *                      the runners before wrote to DIR itself is removed
 *   min_free=MIB       less free space (MiB) in DIR before or after the
 *                      sessions ends the run with exit status 2 ("no space
 *                      left in DIR") instead of a verdict (default
 *                      RUNWORK_MIN_FREE_MIB, 0 = no check)
 *   report=PATH        the report (also to stdout)
 *   scripts=DIR        the test scripts (*.drv; gate-*.drv are gate D's)
 *   filter=GLOB,...    only these tests (names without .drv; default all)
 *   skip=GLOB,...      not these tests (the filter's selection less these; a test the
 *                      filter names exactly runs all the same); the representative
 *                      subset of CMake leaves out the 29-cmp-* scripts it does not need
 *   combos=XX,...      the combinations, the reference first (default
 *                      R5,Cc; Pc is for the prev build)
 *   src=DIR            the sources of @source E / S
 *   corpus_src=DIR     the tokenised corpus tests (@source T: NAME.bb2)
 *   corpus_out=DIR     the corpus ref run's results: its executables
 *                      (@expect corpus) and defaults.xtra (@xtra norunerr
 *                      without the source's own .xtra).  run:NAME/REL names
 *                      them in the run directory (rundir.h) where the
 *                      corpus pass with publish=NAME put them: missing, the
 *                      run ends with exit status 2 and a message that names
 *                      BB2C_TEST_RUN, before any session.  "-": the pass
 *                      has no corpus; a script with @expect corpus or
 *                      @xtra norunerr is a problem then (also in lint)
 *   exe_info=1         corpus_out is the original's (the pass compares with the
 *                      original): the executable of Cc (the port's
 *                      compiler) that differs from it (@expect corpus), and a
 *                      file of that kind in the pair R5-Cc, is
 *                      reported and no failure: against the original only
 *                      results count (the others stay strict)
 *   corpus_out_prev=DIR  the same of the corpus run with the prev build: the
 *                      combination Pc compares its executables
 *                      (@expect corpus) with it (default corpus_out)
 *   run_dir=DIR        the run directory when BB2C_TEST_RUN is not set
 *                      (rundir.h); a run that fails marks the fixtures it
 *                      read, so that the cleanup keeps them
 *   expect_dir=DIR     the scripts' NAME.expect tokenised (NAME.expect.bb2)
 *   cd=DIR             the CD (@source K, @expect cd, the libraries)
 *   libs=DIR           the libraries (deflibs, acidlibs and, if DIR has
 *                      them, defaultdbug, help, help.dat) from DIR instead
 *                      of the CD's BLITZ2; the CD is then optional: without
 *                      it the tests that read it (@source K, @expect cd) are
 *                      left out ("NOCD" in the report) and the rest runs
 *   userlib=PATH       a library file staged in blitz2:userlibs/DIR/ of every
 *                      combination, DIR the name of the file's directory
 *                      (blitz2 loads the directories of userlibs;
 *                      literal/literallib.obj for the CD's Blitz 2, #1018)
 *   libs_prev=DIR      with libs=: the libraries of the combination Pc
 *                      (the prev build's; default libs=)
 *   oracle=PATH        the TED oracle manifest (@expect tedsave)
 *   fonts=DIR          ted_font8.b / ted_font6.b of TED-C (decoding the dumps)
 *   teddrive=, teddrivetest=, tedprobe=, reqtrap=PATH   the tools
 *   ted_ref=, ted_c=, blitz2_ref=, blitz2_c=PATH        R/C and 5/c (a
 *                      program no combination of combos= uses may be "-")
 *   ted_prev=, blitz2_prev=PATH   P and c of the previous commit (the
 *                      combination Pc; needed only when combos= names it:
 *                      it needs both)
 *   intended=ENTRY     a PREV_INTENDED entry (ted_ab:CASE[:PAIR], or ON; any
 *                      number; entries of other tests are ignored): the
 *                      pair Cc-Pc of that case may differ, of all
 *                      cases with ON; a listed case must differ in one (else
 *                      STALE and the pass fails), an unlisted difference
 *                      fails
 *   timeout=SEC        per emulator session (default 120)
 *   budget=SEC         estimated run time (@est) per session (default 60:
 *                      boot ~15 s and gates ~10 s come on top)
 *   parallel=N         emulator sessions at the same time
 *   stack=N            Stack for teddrive (default 40000)
 *   gates=DIR          gate-d.drv and gate-d-rescue.drv (default: scripts)
 *   gates_only=1       only the gates, in one session without a test: gate 0
 *                      and gate D (the environment of the emulator and the
 *                      tools, the same for every test); a pass of the
 *                      fixture the bug-orig tests of TED require.  At the
 *                      end the run is published (RUN/gates_from=NAME, with
 *                      the file gates-ok) when both gates are OK, exit
 *                      status 0, else 1 and nothing is published (a
 *                      published run of an earlier pass is removed at the
 *                      start).  The pass needs the keys of any other
 *                      (work, report, the tools), the rest is not read
 *   gates_from=NAME    the gates were checked by the pass gates_only=1 that
 *                      published NAME (rundir.h): when RUN/NAME/gates-ok is
 *                      there the sessions of this pass leave out gate D and
 *                      the evaluation of gate 0 (about 8 s of each session;
 *                      tedprobe still runs: the memory layout of the tests
 *                      depends on it, #340); without it
 *                      (the runner started by hand) they run the gates as
 *                      always.  With gates_only=1 it is the name to publish
 *   inject=, wbrun=PATH  optional: tools/inject, tools/wbrun for @command
 *                      (tests/bug-orig/amiga)
 *   bugorig=1          the bug-orig mode (tests/bug-orig/ted): every run in
 *                      a session of its own; each combination but the
 *                      first (the reference) gets a verdict against the
 *                      recorded original (orig=, tedab_bugorig_verdict);
 *                      exit status 0 = all FIXED, 1 = REPRODUCED, 3 =
 *                      BROKEN, 4 = DIFFERS (the worst of them: 3 before 4
 *                      before 1), 2 = error
 *   fixed=1            with bugorig=1: the scripts are fixed tests (; @fixed-orig
 *                      #NNN, no pair); every
 *                      combination is judged by the
 *                      script's expectations alone: FIXED (exit status 0)
 *                      or REGRESSED (1, the report names the bug); the
 *                      original TED does not run.  orig= (the recorded
 *                      original a fixed test keeps) is only checked before
 *                      any session: 3 (BROKEN) if it says OK without
 *                      problems
 *   orig=PATH          with bugorig=1: the recorded observation of the
 *                      reference run (tedab.h, tedab_orig_format).  The
 *                      normal run starts no session of the reference; the
 *                      status is 3 (BROKEN) before any session if the file
 *                      says OK without problems, 2 if the file is missing
 *                      or breaks the rule of its wildcard lines
 *   record=check       with orig=: the compare test of the recorded
 *                      original (ctest bug_orig_record_ID, label originals):
 *                      only the reference runs and its observation is
 *                      compared with orig= (wildcard lines included);
 *                      exit status 0 = it matches, 1 = it differs (the
 *                      report names the section and the first differing
 *                      line), 2 = no run or orig= missing or malformed.  No
 *                      file of the source tree is written
 *   record=write       with orig= and record_to=PATH: a recording run of the
 *                      target bug-orig-record: only the reference runs and
 *                      its observation is written to PATH (in the build
 *                      directory; results bug-orig-accept makes orig= from
 *                      two of them); exit status 0, 2 if it did not run
 *   orig_by=TEXT       the note in the first line of the file
 *
 * The runs are packed into sessions (the combinations of a test stay
 * together); the next session starts as soon as one has ended (up to
 * parallel=), so a long session holds back no others.  A session that ends
 * early (hang: time limit) leaves runs
 * that were not reached; they go into a later session once more if their
 * test did not start there or its first run is OK.  The rest stays
 * "NOTRUN".  The limit is wall-clock time: a run it cuts off while the
 * run's log was written at most TEDAB_PROGRESS_SEC seconds before (a host
 * under load, the emulator slowed down: tedab_slow_again) goes again once,
 * in a session of its own with the runs of its test it held back; the
 * session is reported as slow (the log, the report's "== session sNNN
 * slow" line, the @stat verdict "slow").  A log that stood still is a
 * TIMEOUT, as is a second cut-off.  Each session's directory: RUN/sNNN/vol (the volume TEDAB:)
 * and RUN/sNNN/emu (Amiberry), RUN the run directory (work/run-XXXXXX, kept
 * when the run fails); the dumps get a decoded NAME.txt.
 * Tests with @known are not run (unless the filter names them exactly); the
 * report lists them as KNOWN with their reason, they do not fail the run.
 *
 * A pair a script names in @fixed-orig #NNN must differ (FIXED); the same is
 * BROKEN, a failure (the fix does not show: a stale directive).
 *
 * Exit status 0 = all gates and runs OK and every comparison the same (a
 * pair of @fixed-orig: different), 1 = not, 77 = the emulator or a file is
 * missing (skipped), 2 = error.
 */
#define _XOPEN_SOURCE 700       /* strdup, strndup */
#include <dirent.h>
#include <fnmatch.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "amiga_emulation.h"
#include "bugorigcmp.h"
#include "run.h"
#include "rundir.h"
#include "runwork.h"
#include "statline_emulation.h"
#include "tedab.h"
#include "util.h"

#define MAXSESSIONS 200

static const char *me;          /* "tedab run" or "tedab lint", the prefix of the messages */

struct pass {
    char *work, *report, *scripts, *filter, *skip, *combos, *src, *corpus_src, *corpus_out,
         *corpus_out_prev, *run_dir;
    char *expect_dir, *cd, *oracle, *fonts;
    char *teddrive, *teddrivetest, *tedprobe, *reqtrap, *ted_ref, *ted_c, *blitz2_ref, *blitz2_c;
    char *ted_prev, *blitz2_prev;       /* the previous commit: Pc */
    char *libs, *libs_prev;             /* the libraries instead of the CD's */
    char *userlib;                      /* a file for blitz2:userlibs */
    char *inject, *wbrun, *gates, *gates_from;
    char *orig, *orig_by, *record;      /* record=: check or write */
    char *record_to;                    /* record_to= (record=write) */
    struct prevint intended;            /* intended=: PREV_INTENDED (previntended.h) */
    unsigned timeout, budget, parallel, stack, bugorig, fixed, exe_info, gates_only;
    unsigned long long min_free;        /* min_free=: MiB, 0 = no check (runwork.h) */
};

/* one run over all sessions */
struct run {
    struct tedab_run r;
    int state, attempts, done, gates_ok;  /* gates_ok: of its last session */
    unsigned session;           /* the last one it was in */
    int halted;                 /* that session ended because the CPU halted */
    int crashed;                /* that session ended by the crash check */
    char *dir;                  /* its run directory (RUN/sNNN/vol/runs/T/XX) */
    const char *verdict;        /* bug-orig: its verdict ("reference" for the reference) */
    int slow;                   /* how often it went again for a slow session (#1022) */
    int alone;                  /* in a session of its own (with its test's runs that go again) */
};

static struct pass P;
static struct tedab_test *tests;
static size_t ntests;
static struct tedab_test *known;  /* @known, not run */
static size_t nknown;
static struct tedab_test *nocd;   /* they read the CD, which is missing (libs=) */
static size_t nnocd;
static struct run *runs;
static size_t nruns;
static int combo_order[TEDAB_NCOMBOS], ncombo_order;
static int record;                      /* record=check: the compare of the recorded original */
static int lint_mode;                   /* tedab lint: the pass file needs no orig= or fixed= */

/* ----------------------------------------------------------- pass file */

static int parse(const char *text, char *err, size_t errlen)
{
    static const struct {
        const char *key;
        char **dst;
    } strs[] = {
        { "work", &P.work }, { "report", &P.report }, { "scripts", &P.scripts },
        { "filter", &P.filter }, { "skip", &P.skip }, { "combos", &P.combos }, { "src", &P.src },
        { "corpus_src", &P.corpus_src }, { "corpus_out", &P.corpus_out },
        { "corpus_out_prev", &P.corpus_out_prev }, { "run_dir", &P.run_dir },
        { "expect_dir", &P.expect_dir }, { "cd", &P.cd }, { "oracle", &P.oracle },
        { "fonts", &P.fonts }, { "teddrive", &P.teddrive }, { "teddrivetest", &P.teddrivetest },
        { "tedprobe", &P.tedprobe }, { "reqtrap", &P.reqtrap }, { "ted_ref", &P.ted_ref },
        { "ted_c", &P.ted_c }, { "blitz2_ref", &P.blitz2_ref }, { "blitz2_c", &P.blitz2_c },
        { "ted_prev", &P.ted_prev }, { "blitz2_prev", &P.blitz2_prev },
        { "libs", &P.libs }, { "libs_prev", &P.libs_prev }, { "userlib", &P.userlib },
        { "inject", &P.inject }, { "wbrun", &P.wbrun }, { "gates", &P.gates },
        { "gates_from", &P.gates_from },
        { "orig", &P.orig }, { "orig_by", &P.orig_by }, { "record", &P.record },
        { "record_to", &P.record_to },
    };
    static const struct {
        const char *key;
        unsigned *dst;
    } nums[] = {
        { "timeout", &P.timeout }, { "budget", &P.budget }, { "parallel", &P.parallel },
        { "stack", &P.stack }, { "bugorig", &P.bugorig }, { "fixed", &P.fixed },
        { "exe_info", &P.exe_info }, { "gates_only", &P.gates_only },
    };
    const char *line = text;
    unsigned no = 0;
    size_t i;

    P.timeout = 120;
    P.budget = 60;
    P.parallel = 1;
    P.stack = 40000;
    P.min_free = RUNWORK_MIN_FREE_MIB;
    while (*line) {
        const char *eol = strchr(line, '\n'), *v;
        char key[32], *val;
        size_t n;
        int found = 0;

        if (!eol)
            eol = line + strlen(line);
        no++;
        n = (size_t)(eol - line);
        if (n && line[n - 1] == '\r')
            n--;
        if (!n || *line == '#') {
            line = *eol ? eol + 1 : eol;
            continue;
        }
        if (!(v = memchr(line, '=', n)) || (size_t)(v - line) >= sizeof key) {
            snprintf(err, errlen, "line %u: expected KEY=VALUE", no);
            return -1;
        }
        memcpy(key, line, (size_t)(v - line));
        key[v - line] = 0;
        v++;
        val = strndup(v, n - (size_t)(v - line));
        line = *eol ? eol + 1 : eol;
        if (!val)
            return -1;
        for (i = 0; !found && i < sizeof strs / sizeof strs[0]; i++)
            if (!strcmp(key, strs[i].key)) {
                free(*strs[i].dst);
                *strs[i].dst = val;
                found = 1;
            }
        for (i = 0; !found && i < sizeof nums / sizeof nums[0]; i++)
            if (!strcmp(key, nums[i].key)) {
                char *e;
                unsigned long u = strtoul(val, &e, 10);

                if (!*val || *e || !u) {
                    snprintf(err, errlen, "line %u: %s needs a number > 0", no, key);
                    free(val);
                    return -1;
                }
                *nums[i].dst = (unsigned)u;
                free(val);
                found = 1;
            }
        if (!found && !strcmp(key, "min_free")) {
            char *e;
            unsigned long long u = strtoull(val, &e, 10);
            int bad = !*val || *e || *val == '-';

            free(val);
            if (bad) {
                snprintf(err, errlen, "line %u: min_free needs a number (MiB, 0 = no check)", no);
                return -1;
            }
            P.min_free = u;
            found = 1;
        }
        if (!found && !strcmp(key, "intended")) {
            char msg[300];
            int r = prevint_add(&P.intended, val, msg, sizeof msg);

            free(val);
            if (r) {
                snprintf(err, errlen, "line %u: intended=%.200s", no,
                         r < 0 ? msg : "ted_ab:CASE[:PAIR] or ON (a library path is not for ted_ab)");
                return -1;
            }
            found = 1;
        }
        if (!found) {
            snprintf(err, errlen, "line %u: unknown key %s", no, key);
            free(val);
            return -1;
        }
    }
    {
        char **need[] = { &P.work, &P.report, &P.scripts, &P.src, &P.corpus_src, &P.corpus_out,
                          &P.expect_dir, &P.cd, &P.oracle, &P.fonts, &P.teddrive,
                          &P.teddrivetest, &P.tedprobe, &P.reqtrap, &P.ted_ref, &P.ted_c,
                          &P.blitz2_ref, &P.blitz2_c };

        for (i = 0; i < sizeof need / sizeof need[0]; i++)
            if (!*need[i]) {
                snprintf(err, errlen, "work, report, scripts, src, corpus_src, corpus_out, "
                                      "expect_dir, cd, oracle, fonts and the tools are needed");
                return -1;
            }
    }
    /* the gates alone need no tests, combinations or recorded original */
    if (P.gates_only) {
        if (!P.gates_from) {
            snprintf(err, errlen, "gates_only=1 needs gates_from=NAME, the fixture to publish");
            return -1;
        }
        return 0;
    }
    /* the combinations */
    {
        char *c = strdup(P.combos ? P.combos : "R5,Cc"), *w, *save = NULL;

        for (w = c ? strtok_r(c, ",", &save) : NULL; w; w = strtok_r(NULL, ",", &save)) {
            int k = tedab_combo(w);

            if (k < 0 || ncombo_order >= TEDAB_NCOMBOS) {
                snprintf(err, errlen, "combos: unknown or too many: %s", w);
                free(c);
                return -1;
            }
            if (k == TEDAB_PC && !P.ted_prev) {
                snprintf(err, errlen, "combos: %s needs ted_prev=", w);
                free(c);
                return -1;
            }
            if (k == TEDAB_PC && !P.blitz2_prev) {
                snprintf(err, errlen, "combos: Pc needs blitz2_prev=");
                free(c);
                return -1;
            }
            combo_order[ncombo_order++] = k;
        }
        free(c);
        if (!ncombo_order) {
            snprintf(err, errlen, "combos: none");
            return -1;
        }
    }
    /* the bug-orig mode is judged against the recorded original (orig=);
       its reference, the first combination, only runs for the compare test
       of the recorded original (record=check) */
    if (P.bugorig && !P.orig && !P.fixed && !lint_mode) {
        snprintf(err, errlen, "bugorig=1 needs orig=, the recorded observation of the original, "
                              "or fixed=1 (fixed tests)");
        return -1;
    }
    if (P.fixed && (!P.bugorig || P.record)) {
        snprintf(err, errlen, "fixed=1 belongs to bugorig=1 and not to record= (the compare of "
                              "the recorded original runs the reference)");
        return -1;
    }
    if (P.orig && !P.bugorig) {
        snprintf(err, errlen, "orig= belongs to bugorig=1");
        return -1;
    }
    if (P.orig && !P.fixed && ncombo_order < 2) {
        snprintf(err, errlen, "orig=: the reference and another combination are needed");
        return -1;
    }
    if (P.record && ((strcmp(P.record, "check") && strcmp(P.record, "write")) || !P.orig)) {
        snprintf(err, errlen, "record=check or record=write, with orig=");
        return -1;
    }
    if (!P.record_to != !(P.record && !strcmp(P.record, "write"))) {
        snprintf(err, errlen, "record=write and record_to=PATH belong together");
        return -1;
    }
    if (P.orig && !P.fixed) {
        record = P.record != NULL;
        if (record)
            ncombo_order = 1;
        else {
            memmove(combo_order, combo_order + 1, (size_t)(--ncombo_order) * sizeof *combo_order);
        }
    }
    return 0;
}

/* ----------------------------------------------------------------- tests */

static int by_name(const void *a, const void *b)
{
    return strcmp(*(char *const *)a, *(char *const *)b);
}

/* 0 = not selected (or left out by skip=), 1 = by a glob (or no filter), 2 = by its exact name */
static int selected(const char *name)
{
    char *f, *w, *save = NULL;
    int hit = 0;

    if (P.filter && *P.filter) {
        f = strdup(P.filter);
        for (w = f ? strtok_r(f, ",", &save) : NULL; w && !hit; w = strtok_r(NULL, ",", &save))
            hit = !strcmp(w, name) ? 2 : !fnmatch(w, name, 0);
        free(f);
    } else {
        hit = 1;
    }
    if (hit == 1 && P.skip && *P.skip) {
        f = strdup(P.skip);
        for (w = f ? strtok_r(f, ",", &save) : NULL; w && hit; w = strtok_r(NULL, ",", &save))
            if (!fnmatch(w, name, 0))
                hit = 0;
        free(f);
    }
    return hit;
}

/* whether the test reads the corpus run: @expect corpus, @xtra norunerr */
static int uses_corpus(const struct tedab_test *t)
{
    for (size_t k = 0; k < t->nexpects; k++)
        if (!strcmp(t->expects[k].kind, "corpus"))
            return 1;
    return t->norunerr;
}

/* all scripts parsed and checked (lint); the selected ones in tests[];
   returns the number of problems */
static int load_tests(FILE *log)
{
    DIR *d = opendir(P.scripts);
    struct dirent *e;
    char **names = NULL;
    size_t n = 0, i;
    int bad = 0;

    if (!d) {
        fprintf(log, "%s: no %s\n", me, P.scripts);
        return 1;
    }
    while ((e = readdir(d))) {
        size_t l = strlen(e->d_name);
        char **nn;

        if (l < 5 || strcmp(e->d_name + l - 4, ".drv"))
            continue;
        if (!(nn = realloc(names, (n + 1) * sizeof *nn)))
            break;
        names = nn;
        names[n++] = strndup(e->d_name, l - 4);
    }
    closedir(d);
    qsort(names, n, sizeof *names, by_name);
    tests = calloc(n + 1, sizeof *tests);
    known = calloc(n + 1, sizeof *known);
    nocd = calloc(n + 1, sizeof *nocd);
    for (i = 0; tests && known && nocd && i < n; i++) {
        char *path = str_printf("%s/%s.drv", P.scripts, names[i]), err[300];
        size_t len;
        char *text = path ? (char *)read_file(path, &len) : NULL;
        int gate = !strncmp(names[i], "gate-", 5), k, sel;

        free(path);
        if (!text) {
            fprintf(log, "%s.drv: cannot read\n", names[i]);
            bad++;
            continue;
        }
        {
            char *buf = NULL;
            size_t blen = 0;
            FILE *m = open_memstream(&buf, &blen);

            if (m) {
                k = tedab_lint(text, m);
                fclose(m);
                if (k) {
                    const char *l;

                    for (l = buf; l && *l;) {
                        const char *eol = strchr(l, '\n');

                        if (!eol)
                            eol = l + strlen(l);
                        fprintf(log, "%s.drv: %.*s\n", names[i], (int)(eol - l), l);
                        l = *eol ? eol + 1 : eol;
                    }
                    bad += k;
                }
                free(buf);
            }
        }
        if (!gate) {
            struct tedab_test t;

            if (tedab_test_parse_mode(names[i], text, &t, err, sizeof err, (int)P.bugorig)) {
                fprintf(log, "%s\n", err);
                tedab_test_free(&t);
                bad++;
            } else if (!(sel = selected(names[i])))
                tedab_test_free(&t);
            else if (!strcmp(P.corpus_out, "-") && uses_corpus(&t)) {
                fprintf(log, "%s: reads the corpus run (@expect corpus or @xtra norunerr), but the "
                        "pass has corpus_out=-\n", names[i]);
                tedab_test_free(&t);
                bad++;
            }
            else if (t.known && sel < 2)
                known[nknown++] = t;       /* a known failure: only by name */
            else if (!lint_mode && P.libs && tedab_needs_cd(&t) && access(P.cd, R_OK | X_OK))
                nocd[nnocd++] = t;         /* no CD: only the tests that need none */
            else
                tests[ntests++] = t;
        }
        free(text);
    }
    for (i = 0; i < n; i++)
        free(names[i]);
    free(names);
    return bad;
}

/* -------------------------------------------------------------- staging */

static int copy_to(const char *from, const char *dir, const char *name)
{
    char *to = str_printf("%s/%s", dir, name);
    int r = to && !copy_file(from, to) ? 0 : -1;

    free(to);
    return r;
}

/* the files of a test below work/staged/TEST/: the source (t->file), its
   .xtra, blitzeditor.opts; 0 = ok, 77 = something missing (message) */
static int stage_test(const struct tedab_test *t, FILE *log)
{
    char *dir = str_printf("%s/staged/%s", P.work, t->name), *src = NULL, *xtra = NULL;
    size_t len;
    uint8_t *data;
    int r = 0;

    if (!dir || mkdir_p(dir)) {
        free(dir);
        return 2;
    }
    switch (t->src_kind) {
    case 'T':
        src = str_printf("%s/%s.bb2", P.corpus_src, t->src_arg);
        break;
    case 'E':
        /* as text: TED tokenises it when it loads it (the long line is
           longer than tedsrc tok takes) */
        src = str_printf("%s/%s.bas", P.src, t->src_arg);
        break;
    case 'S':
        src = str_printf("%s/%s.bb2", P.src, t->src_arg);
        xtra = str_printf("%s/%s.bb2.xtra", P.src, t->src_arg);
        break;
    case 'F':                   /* one of the @file, below */
        break;
    case 'K':
        src = tedab_resolve(P.cd, t->src_arg);
        {
            char *x = str_printf("%s.xtra", t->src_arg);

            xtra = x ? tedab_resolve(P.cd, x) : NULL;
            free(x);
        }
        if (!src) {
            fprintf(log, "%s: %s: no %s on the CD %s\n", me, t->name, t->src_arg, P.cd);
            r = 77;
        }
        break;
    }
    if (!r && src && copy_to(src, dir, t->file)) {
        fprintf(log, "%s: %s: cannot copy %s\n", me, t->name, src);
        r = 77;
    }
    for (size_t k = 0; !r && k < t->nfiles; k++) {
        char *to = str_printf("%s/%s", dir, t->files[k].name);

        r = to && !write_file(to, t->files[k].data, t->files[k].len) ? 0 : 2;
        free(to);
    }
    if (!r && t->file) {
        char *xname = str_printf("%s.xtra", t->file), *from = NULL;
        int own = xtra && !access(xtra, R_OK);

        if (t->norunerr) {
            /* runtime errors and debugger off: bytes 2-5 of the .xtra */
            char *dflt = str_printf("%s/defaults.xtra", P.corpus_out);

            from = own ? xtra : dflt;
            data = from ? read_file(from, &len) : NULL;
            if (!data || len < 6) {
                fprintf(log, "%s: %s: no %s (the corpus test makes it)\n", me, t->name,
                        from ? from : "defaults.xtra");
                r = 77;
            } else {
                char *to = str_printf("%s/%s", dir, xname);

                memset(data + 2, 0, 4);
                r = to && !write_file(to, data, len) ? 0 : 2;
                free(to);
            }
            free(data);
            free(dflt);
        } else if (own && copy_to(xtra, dir, xname))
            r = 2;
        free(xname);
    }
    if (!r && t->opts) {
        uint8_t o[50];
        char err[200], *to = str_printf("%s/blitzeditor.opts", dir);

        r = !tedab_opts_file(t->opts, o, err, sizeof err) && to && !write_file(to, o, sizeof o)
            ? 0 : 2;
        free(to);
    }
    free(src);
    free(xtra);
    free(dir);
    return r;
}

static char *session_dir(unsigned s, const char *sub)
{
    return str_printf("%s/s%03u/%s", P.work, s, sub);
}

/* copies the files of staged/TEST: blitzeditor.opts to L/, the rest to work/ */
static int stage_run(const struct tedab_test *t, const char *rundir)
{
    char *from = str_printf("%s/staged/%s", P.work, t->name);
    char *work = str_printf("%s/work", rundir), *l = str_printf("%s/L", rundir);
    char *out = str_printf("%s/out", rundir);
    DIR *d = from ? opendir(from) : NULL;
    struct dirent *e;
    int r = d && work && l && out && !mkdir_p(work) && !mkdir_p(l) && !mkdir_p(out) ? 0 : -1;

    while (!r && (e = readdir(d))) {
        char *f;

        if (e->d_name[0] == '.')
            continue;
        f = str_printf("%s/%s", from, e->d_name);
        r = f && !copy_to(f, strcmp(e->d_name, "blitzeditor.opts") ? work : l, e->d_name)
            ? 0 : -1;
        free(f);
    }
    if (d)
        closedir(d);
    free(from);
    free(work);
    free(l);
    free(out);
    return r;
}

/* the session's volume: tools, gate, the combinations, the runs */
static int stage_session(unsigned s, const struct tedab_run *rs, size_t n, FILE *log)
{
    static const char *const libs[] = { "deflibs", "acidlibs", "defaultdbug", "help",
                                        "help.dat" };
    char *vol = session_dir(s, "vol"), *dir;
    const char *tools[6] = { P.tedprobe, P.teddrive, P.teddrivetest, P.reqtrap, P.inject,
                             P.wbrun };
    static const char *const tnames[6] = { "tedprobe", "teddrive", "teddrivetest", "reqtrap",
                                           "inject", "wbrun" };
    int r = vol ? 0 : -1, c;
    size_t i, k;

    for (i = 0; !r && i < 6; i++) {
        if (!tools[i])
            continue;
        dir = str_printf("%s/tools", vol);
        r = dir && !mkdir_p(dir) && !copy_to(tools[i], dir, tnames[i]) ? 0 : -1;
        free(dir);
    }
    if (!r) {
        char *g = str_printf("%s/gate", vol), *go = str_printf("%s/gate/out", vol);
        char *d1 = str_printf("%s/gate-d.drv", P.gates ? P.gates : P.scripts);
        char *d2 = str_printf("%s/gate-d-rescue.drv", P.gates ? P.gates : P.scripts);

        r = g && go && d1 && d2 && !mkdir_p(go) && !copy_to(d1, g, "gate-d.drv")
            && !copy_to(d2, g, "gate-d-rescue.drv") ? 0 : -1;
        free(g);
        free(go);
        free(d1);
        free(d2);
    }
    for (c = 0; !r && c < TEDAB_NCOMBOS; c++) {
        int used = 0;

        for (i = 0; i < n; i++)
            used |= rs[i].combo == c;
        if (!used)
            continue;
        dir = str_printf("%s/combo/%s/blitz2", vol, tedab_combo_names[c]);
        r = dir && !mkdir_p(dir) ? 0 : -1;
        if (!r)
            r = copy_to(c == TEDAB_R5 ? P.blitz2_ref
                        : c == TEDAB_PC ? P.blitz2_prev : P.blitz2_c, dir, "blitz2")
                || copy_to(c == TEDAB_R5 ? P.ted_ref
                           : c == TEDAB_PC ? P.ted_prev : P.ted_c, dir, "ted")
                ? -1 : 0;
        for (k = 0; !r && k < sizeof libs / sizeof libs[0]; k++) {
            const char *ldir = c == TEDAB_PC && P.libs_prev ? P.libs_prev : P.libs;
            char *rel = ldir ? NULL : str_printf("BLITZ2/%s", libs[k]);
            char *from = ldir ? str_printf("%s/%s", ldir, libs[k])
                         : rel ? tedab_resolve(P.cd, rel) : NULL;

            /* libs=: deflibs and acidlibs must be there, the rest is optional */
            if (from && ldir && k >= 2 && access(from, R_OK)) {
                free(from);
                from = NULL;
            }
            if (from && copy_to(from, dir, libs[k]))
                r = -1;
            free(from);
            free(rel);
        }
        if (!r) {
            char *u = str_printf("%s/userlibs", dir);

            r = u && !mkdir_p(u) ? 0 : -1;
            if (!r && P.userlib) {
                const char *base = strrchr(P.userlib, '/'), *d = base;
                char *sub = NULL;

                while (d && d > P.userlib && d[-1] != '/')
                    d--;
                if (base && d && d < base)
                    sub = str_printf("%s/%.*s", u, (int)(base - d), d);
                r = sub && !mkdir_p(sub) && !copy_to(P.userlib, sub, base + 1) ? 0 : -1;
                free(sub);
            }
            free(u);
        }
        free(dir);
    }
    for (i = 0; !r && i < n; i++) {
        char *from = str_printf("%s/%s.drv", P.scripts, rs[i].test->name);
        char *td = str_printf("%s/tests", vol), *name = str_printf("%s.drv", rs[i].test->name);
        char *rd = str_printf("%s/runs/%s/%s", vol, rs[i].test->name,
                              tedab_combo_names[rs[i].combo]);

        r = from && td && name && rd && !mkdir_p(td) && !copy_to(from, td, name)
            && !stage_run(rs[i].test, rd) ? 0 : -1;
        free(from);
        free(td);
        free(name);
        free(rd);
    }
    if (r)
        fprintf(log, "%s: cannot set up %s\n", me, vol ? vol : "the session");
    free(vol);
    return r;
}

/* ------------------------------------------------------------ sessions */

struct session {
    unsigned no;
    size_t *ids, n;             /* its runs: runs[ids[0..n)] */
    char *script;               /* until it has started */
    struct amiga_emulation *e;
    int gates_ok;
    struct text gate, events;
    struct statline stat;       /* its @stat line (statline.h); test[0]: joined */
    size_t run;                 /* its first run (runs[]) */
    struct text slow;           /* the runs the limit cut off while they made progress */
};

/* the next session from the queue: whole tests up to the budget */
static size_t take(size_t *queue, size_t nq, size_t *pos)
{
    size_t start = *pos, i = start;
    unsigned used = 0;

    if (P.bugorig) {            /* one run per session */
        *pos = start + (start < nq);
        return *pos - start;
    }
    /* runs again after a slow session: alone, with the runs of their test
       that go again with them (#1022) */
    if (start < nq && runs[queue[start]].alone) {
        const struct tedab_test *t = runs[queue[start]].r.test;

        while (i < nq && runs[queue[i]].alone && runs[queue[i]].r.test == t)
            i++;
        *pos = i;
        return i - start;
    }
    while (i < nq && !runs[queue[i]].alone) {
        const struct tedab_test *t = runs[queue[i]].r.test;
        size_t j = i;
        unsigned cost = 0;

        while (j < nq && runs[queue[j]].r.test == t && !runs[queue[j]].alone) {
            cost += (unsigned)t->est;
            j++;
        }
        if (i > start && used + cost > P.budget)
            break;
        used += cost;
        i = j;
    }
    *pos = i;
    return i - start;
}

/* decoded text next to every dump of a run */
static void decode_dumps(const char *rundir, const struct teddump_fonts *f, int fh)
{
    char *out = str_printf("%s/out", rundir);
    DIR *d = out ? opendir(out) : NULL;
    struct dirent *e;

    while (d && (e = readdir(d))) {
        size_t l = strlen(e->d_name);
        char *p, *q, *txt, err[200];
        struct teddump dump;

        if (l < 5 || strcmp(e->d_name + l - 4, ".scr"))
            continue;
        p = str_printf("%s/%s", out, e->d_name);
        q = str_printf("%s/%.*s.txt", out, (int)(l - 4), e->d_name);
        if (p && q && !teddump_load(p, &dump, err, sizeof err)) {
            if ((txt = teddump_text(&dump, f, fh))) {
                write_file(q, txt, strlen(txt));
                free(txt);
            }
            teddump_free(&dump);
        }
        free(p);
        free(q);
    }
    if (d)
        closedir(d);
    free(out);
}

/* teddrive marked the failure as #340 (TED's a0toname split the file name) */
static int hit340(const struct run *r)
{
    char *res = NULL, *out = r->dir ? str_printf("%s/out/result", r->dir) : NULL;
    size_t n;
    int hit;

    if (out)
        res = (char *)read_file(out, &n);
    free(out);
    hit = res && strstr(res, "(#340") != NULL;
    free(res);
    return hit;
}

static const char *state_text(const struct run *r, char *buf, size_t len)
{
    char *res = NULL, *out = r->dir ? str_printf("%s/out/result", r->dir) : NULL;
    size_t n;

    if (out)
        res = (char *)read_file(out, &n);
    free(out);
    if (res) {
        char *e = res + strlen(res);

        while (e > res && (e[-1] == '\n' || e[-1] == '\r' || e[-1] == ' '))
            *--e = 0;
    }
    switch (r->state) {
    case TEDAB_NOTRUN:
        snprintf(buf, len, "NOTRUN");
        break;
    case TEDAB_SKIPPED:
        snprintf(buf, len, "SKIPPED (reference not OK)");
        break;
    case TEDAB_STARTED:
        /* started, no end: the session ended at its limit, or earlier
           because the emulated CPU halted or the crash check ended it */
        if (r->halted)
            snprintf(buf, len, res && *res ? "HALT (%s)" : "HALT", res);
        else if (r->crashed)
            snprintf(buf, len, res && *res ? "CRASH (%s)" : "CRASH", res);
        else
            snprintf(buf, len, res && *res ? "TIMEOUT (%s)" : "TIMEOUT", res);
        break;
    default:
        snprintf(buf, len, "%s", res && *res ? res : "NORESULT");
    }
    free(res);
    return buf;
}

/* bug-orig: the order of the verdicts for the exit status (the worst wins:
   an error, BROKEN, DIFFERS, REPRODUCED, FIXED) */
static int verdict_rank(int v)
{
    return v == 2 ? 4 : v == TEDAB_BROKEN ? 3 : v == TEDAB_DIFFERS ? 2 : v;
}

/* the observation of a run: its state and the problems of its
   expectations (without the combination name) */
static void observe(const struct tedab_test *t, const struct run *r, char *state, size_t slen,
                    struct text *problems)
{
    char *staged = str_printf("%s/staged/%s/%s", P.work, t->name, t->file ? t->file : "");
    struct tedab_sources src = { "-", staged, P.expect_dir, P.corpus_out, P.cd, P.oracle,
                                P.corpus_out_prev, (int)P.exe_info };

    state_text(r, state, slen);
    tedab_check_expects(t, r->dir, &src, problems);
    free(staged);
}

/* bug-orig: the recorded original (orig=, loaded by load_orig) */
static char *orig_state, *orig_problems;

/* a fixed bug-orig test (fixed=1, @fixed-orig #N): the verdict of every
   combination from its expectations alone; REGRESSED names the bug;
   *worst = the worst exit status (REGRESSED counts as 1) */
static void fixed_verdicts(const struct tedab_test *t, struct run **tr, struct text *rep,
                           int *worst)
{
    int c;

    for (c = 0; c < ncombo_order; c++) {
        int cc = combo_order[c], v, rc;
        char ps[300];
        struct text pp = { 0 };

        if (!tr[cc])
            continue;
        observe(t, tr[cc], ps, sizeof ps, &pp);
        if (!strncmp(ps, "NOTRUN", 6) || !strncmp(ps, "SKIPPED", 7) || !tr[cc]->gates_ok)
            v = 2;
        else
            v = tedab_fixed_verdict(ps, pp.p ? pp.p : "");
        tr[cc]->verdict = v == 2 ? "NOTRUN" : tedab_verdict_name(v);
        if (v == 2)
            text_add(rep, "  bug-orig %s (fixed #%u): NOT RUN\n", tedab_combo_names[cc],
                     t->fixed_bug);
        else if (v == TEDAB_REGRESSED)
            text_add(rep, "  bug-orig %s: REGRESSED: bug #%u is fixed, but the expected behaviour "
                          "does not show (%s)\n%s", tedab_combo_names[cc], t->fixed_bug, ps,
                     pp.p ? pp.p : "");
        else
            text_add(rep, "  bug-orig %s: FIXED #%u\n", tedab_combo_names[cc], t->fixed_bug);
        rc = v == TEDAB_REGRESSED ? 1 : v;
        if (*worst < 0 || verdict_rank(rc) > verdict_rank(*worst))
            *worst = rc;
        free(pp.p);
    }
}

/* bug-orig: the verdict of every combination against the recorded original
   into the report; *worst = the worst exit status */
static void bugorig_verdicts(const struct tedab_test *t, struct run **tr, struct text *rep,
                             int *worst)
{
    int c;

    for (c = 0; c < ncombo_order; c++) {
        int cc = combo_order[c], v;
        char ps[300];
        struct text pp = { 0 };

        if (!tr[cc])
            continue;
        observe(t, tr[cc], ps, sizeof ps, &pp);
        if (!strncmp(ps, "NOTRUN", 6) || !strncmp(ps, "SKIPPED", 7) || !tr[cc]->gates_ok)
            v = 2;              /* not run (or the tools failed): no verdict */
        else
            /* the recorded state and problems are all of the original there
               is: no comparison of the whole run directories */
            v = tedab_bugorig_verdict(orig_state, orig_problems, ps, pp.p ? pp.p : "", 0);
        tr[cc]->verdict = v == 2 ? "NOTRUN" : tedab_verdict_name(v);
        text_add(rep, "  bug-orig %s against the recorded original: %s\n", tedab_combo_names[cc],
                 v == 2 ? "NOT RUN" : tedab_verdict_name(v));
        if (*worst < 0 || verdict_rank(v) > verdict_rank(*worst))
            *worst = v;
        free(pp.p);
    }
}

/* the compare test of the recorded original (record=check): the
   observation of the reference run against orig=; *worst = 0 the same, 1
   it differs, 2 no observation or no recorded original.  record=write: the
   observation into record_to=; *worst = 0 written, 2 not */
static void record_orig(const struct tedab_test *t, struct run **tr, struct text *rep, int *worst)
{
    int ref = combo_order[0];
    char rs[300], err[600];
    struct text rp = { 0 }, f;

    if (!tr[ref] || !tr[ref]->gates_ok) {
        text_add(rep, "  bug-orig: no run of the reference %s\n", tedab_combo_names[ref]);
        *worst = 2;
        return;
    }
    observe(t, tr[ref], rs, sizeof rs, &rp);
    if (!strncmp(rs, "NOTRUN", 6) || !strncmp(rs, "SKIPPED", 7)) {
        text_add(rep, "  bug-orig: the reference %s did not run\n", tedab_combo_names[ref]);
        *worst = 2;
    } else if (rp.bad || tedab_orig_format(rs, rp.p ? rp.p : "", P.orig_by, &f, err, sizeof err)) {
        text_add(rep, "  bug-orig: %s\n", rp.bad ? "out of memory" : err);
        *worst = 2;
    } else if (P.record_to) {
        /* a recording run of the target bug-orig-record: into the build
           directory, never orig= */
        if (write_file(P.record_to, f.p, f.n)) {
            text_add(rep, "  bug-orig: cannot write %s\n", P.record_to);
            *worst = 2;
        } else {
            text_add(rep, "  bug-orig %s: the observation of the original in %s (state %s)\n",
                     tedab_combo_names[ref], P.record_to, rs);
            if (*worst < 0)
                *worst = 0;
        }
        tr[ref]->verdict = "recorded";
        free(f.p);
    } else {
        size_t len;
        char *text = (char *)read_file(P.orig, &len);
        struct bugorigcmp_obs o, g;
        int r = 2;

        if (!text)
            snprintf(err, sizeof err, "no %s, the recorded observation of the original: record "
                     "it with the target bug-orig-record", P.orig);
        else if (!bugorigcmp_parse(text, P.orig, BUGORIGCMP_ORIG, &o, err, sizeof err)) {
            if (!bugorigcmp_parse(f.p, "the observation", BUGORIGCMP_RUN, &g, err, sizeof err)) {
                r = bugorigcmp_compare(&o, &g, err, sizeof err);
                bugorigcmp_free(&g);
            }
            bugorigcmp_free(&o);
        }
        free(text);
        if (r == 2)
            text_add(rep, "  bug-orig: %s\n", err);
        else if (r)
            text_add(rep, "  bug-orig %s against its recorded observation %s: DIFFERS: %s - the "
                          "original or the recording changed: record it again with the target "
                          "bug-orig-record and review the difference\n",
                     tedab_combo_names[ref], P.orig, err);
        else
            text_add(rep, "  bug-orig %s against its recorded observation %s: SAME\n",
                     tedab_combo_names[ref], P.orig);
        if (*worst < 0 || verdict_rank(r) > verdict_rank(*worst))
            *worst = r;
        tr[ref]->verdict = r == 2 ? "NOTRUN" : r ? "differs" : "same";
        free(f.p);
    }
    free(rp.p);
}

/* the recorded original of a bug-orig pass: 0 = loaded, 3 = BROKEN (the
   original shows the expected behaviour: OK without a problem; the test
   would not show a bug), 2 = error (the file is missing: it is recorded
   by the target bug-orig-record; or malformed) */
static int load_orig(FILE *log)
{
    size_t len;
    char err[600], *text = (char *)read_file(P.orig, &len);

    if (!text) {
        fprintf(log, "%s: no %s, the recorded observation of the original: record it with "
                "the target bug-orig-record\n", me, P.orig);
        return 2;
    }
    /* its wildcard lines each behind a "# varies: REASON" line */
    if (bugorigcmp_check_varies(text, P.orig, err, sizeof err)) {
        fprintf(log, "%s: %s\n", me, err);
        free(text);
        return 2;
    }
    bugorigcmp_strip_varies(text);
    if (tedab_orig_parse(text, &orig_state, &orig_problems, err, sizeof err)) {
        fprintf(log, "%s: %s: %s\n", me, P.orig, err);
        free(text);
        return 2;
    }
    free(text);
    if (!strcmp(orig_state, "OK") && !*orig_problems) {
        fprintf(log, "BROKEN TEST: the original shows the expected (correct) behaviour (%s) - "
                "it does not have the bug, or the expectation describes the bug\n", P.orig);
        return 3;
    }
    return 0;
}

/* removes what the runners before the run directories left in work=
   (sNNN/, staged/: they emptied it and worked in it directly), so that
   nothing reads those files any more; the run directories stay (runwork.h) */
static void clean_fixed_layout(const char *work)
{
    DIR *d = opendir(work);
    struct dirent *e;

    while (d && (e = readdir(d))) {
        char *path;

        if (e->d_name[0] == '.' || !strncmp(e->d_name, RUNWORK_PREFIX, strlen(RUNWORK_PREFIX)))
            continue;
        if ((path = str_printf("%s/%s", work, e->d_name)))
            rm_tree(path);
        free(path);
    }
    if (d)
        closedir(d);
}

/* the file in the published run of the gates pass (gates_only=1) that says
   both gates were OK */
#define GATES_OK_FILE "gates-ok"

/* the gates of this pass were checked before for the whole run: the pass
   key gates_from=NAME and RUN/NAME/gates-ok (rundir.h) there; the run that
   made it removes it again at its start, so a failed gates pass leaves none */
static int gates_checked(void)
{
    char *dir = P.gates_from ? rundir_path(P.run_dir) : NULL;
    char *path = dir ? str_printf("%s/%s/" GATES_OK_FILE, dir, P.gates_from) : NULL;
    int ok = path && !access(path, R_OK);

    free(path);
    free(dir);
    return ok;
}

/* gates_only=1: the gates alone, in one session without a test.  Exit
   status 0 both gates OK (the run is published as gates_from=), 1 not, 2
   error, 77 no emulator */
static int run_gates(FILE *log)
{
    const char *files[] = { P.teddrive, P.teddrivetest, P.tedprobe, P.reqtrap };
    struct runwork rw = { NULL, NULL, -1 };
    char *base = P.work, werr[400], *dir, *path, *script, *sp, *gd;
    struct amiga_emulation *e = NULL;
    struct amiga_emulation_mount mnt;
    struct amiga_emulation_params ep = { 0 };
    struct text gate = { 0 };
    struct statline stat;
    enum amiga_emulation_status st;
    int rc = 2, ok, started = 0;
    size_t i;

    for (i = 0; i < sizeof files / sizeof files[0]; i++)
        if (access(files[i], R_OK)) {
            fprintf(log, "%s: no %s - skipped\n", me, files[i]);
            return 77;
        }
    /* an earlier run's mark goes first: a failed run leaves none */
    dir = rundir_path(P.run_dir);
    path = dir ? str_printf("%s/%s/" GATES_OK_FILE, dir, P.gates_from) : NULL;
    if (path)
        unlink(path);
    free(path);
    free(dir);
    if (runwork_open(&rw, P.work, werr, sizeof werr)) {
        fprintf(log, "%s: %s\n", me, werr);
        return 2;
    }
    base = P.work;
    P.work = rw.dir;
    if (runwork_space(base, P.min_free, werr, sizeof werr)) {
        fprintf(log, "%s: %s\n", me, werr);
        goto out;
    }
    if (stage_session(1, NULL, 0, log))
        goto out;
    if (!(script = tedab_session_script(NULL, 0, P.stack, 1)) || tedab_check_script(script, log)) {
        free(script);
        goto out;
    }
    sp = session_dir(1, "vol/session.script");
    if (sp)
        write_file(sp, script, strlen(script));
    free(sp);
    {
        char *vol = session_dir(1, "vol"), *emu = session_dir(1, "emu"), err[300] = "";

        if (!vol || !emu || mkdir_p(emu)) {
            free(vol);
            free(emu);
            free(script);
            goto out;
        }
        mnt = (struct amiga_emulation_mount){ TEDAB_VOL, vol, 1 };
        ep.mounts = &mnt;
        ep.nmounts = 1;
        ep.script = script;
        ep.timeout = P.timeout;
        ep.work_dir = emu;
        e = amiga_emulation_start(&ep, err, sizeof err);
        free(vol);
        free(emu);
        if (!e) {
            fprintf(log, "%s: %s - skipped\n", me, err);
            free(script);
            rc = 77;
            goto out;
        }
    }
    free(script);
    started = 1;
    st = amiga_emulation_join(e);
    statline_session(&stat, base, "gates", e);
    stat.runs = 0;
    amiga_emulation_free(e);
    gd = session_dir(1, "vol/gate/out");
    ok = gd ? tedab_eval_gate(gd, &gate) : 0;
    free(gd);
    statline_set(stat.verdict, sizeof stat.verdict, ok ? "ok" : "fail");
    {
        struct text rep = { 0 };

        text_add(&rep, "== gates: session %s\n%s== gates %s\n", amiga_emulation_status_name(st),
                 gate.p ? gate.p : "", ok ? "OK" : "FAILED");
        if (rep.bad || write_file(P.report, rep.p, rep.n)) {
            fprintf(log, "%s: cannot write %s\n", me, P.report);
            free(rep.p);
            goto out;
        }
        fwrite(rep.p, 1, rep.n, log);
        free(rep.p);
    }
    statline_write(log, &stat);
    rc = ok ? 0 : 1;
    if (ok) {
        char *mark = str_printf("%s/" GATES_OK_FILE, P.work);

        /* the run itself is the fixture: the mark says it is complete */
        if (!mark || write_file(mark, "gates OK\n", 9))
            rc = 2;
        free(mark);
    }
out:
    free(gate.p);
    if (rw.fd >= 0) {
        rc = runwork_finish(&rw, started, rc, rc == 0 ? P.gates_from : NULL, P.run_dir, log, me);
        P.work = base;
    }
    return rc;
}

static int run(FILE *log)
{
    /* the original TED only runs for the compare test of the recorded original */
    unsigned used = 0;          /* the combinations of combos= */
    int cu;

    for (cu = 0; cu < ncombo_order; cu++)
        used |= 1u << combo_order[cu];
    const char *files[] = { P.teddrive, P.teddrivetest, P.tedprobe, P.reqtrap,
                            (P.orig && !record) || P.fixed ? P.ted_c
                            : used & (1u << TEDAB_R5) ? P.ted_ref : NULL,
                            P.ted_c,
                            used & (1u << TEDAB_R5) ? P.blitz2_ref : NULL,
                            P.blitz2_c, P.oracle, P.ted_prev, P.blitz2_prev };
    struct session *ss = NULL;
    size_t *queue = NULL, nq = 0, i, k;
    struct teddump_fonts fonts;
    unsigned nsess = 0, running = 0;     /* running: sessions started, not evaluated */
    struct session *pending = NULL;     /* staged, waiting for a slot */
    struct amiga_emulation **act = NULL; /* act[no - 1]: the running sessions */
    int told = 0;
    struct text rep = { 0 }, pdiff = { 0 };     /* pdiff: PREV_INTENDED entries of the differences */
    int rc = 2, all_ok = 1, c, worst = -1;
    struct runwork rw = { NULL, NULL, -1 };
    char *base = P.work, werr[400];     /* work=; P.work is the run directory while it runs */
    int started = 0;                    /* a session has started */
    char fixtures[2][64];               /* the fixtures of corpus_out=run:... read */
    size_t nfix = 0;
    int gates_before = gates_checked();   /* gate 0 and D were checked for the whole run */

    /* the recorded original against the expectations, before any session:
       the test shows no bug (BROKEN), or the recording is missing */
    if (P.orig && !record && (rc = load_orig(log)))
        return rc;
    for (i = 0; i < sizeof files / sizeof files[0]; i++)
        if (files[i] && access(files[i], R_OK)) {
            fprintf(log, "%s: no %s - skipped\n", me, files[i]);
            return 77;
        }
    if (!P.libs && access(P.cd, R_OK | X_OK)) {
        fprintf(log, "%s: no CD %s - skipped\n", me, P.cd);
        return 77;
    }
    if (P.libs) {
        char *dl = str_printf("%s/deflibs", P.libs), *al = str_printf("%s/acidlibs", P.libs);
        int miss = !dl || !al || access(dl, R_OK) || access(al, R_OK);

        free(dl);
        free(al);
        if (miss) {
            fprintf(log, "%s: no deflibs/acidlibs in %s - skipped\n", me, P.libs);
            return 77;
        }
    }
    if (nnocd)
        fprintf(log, "%s: no CD %s: %zu tests that read it left out\n", me, P.cd, nnocd);
    if (teddump_load_fonts(P.fonts, &fonts)) {
        fprintf(log, "%s: no fonts in %s\n", me, P.fonts);
        return 2;
    }
    if (!(ss = calloc(MAXSESSIONS + 1, sizeof *ss)))
        return 2;
    /* the input in the run directory (corpus_out=run:NAME/DIR): the fixture
       must be there, else exit status 2 and no session */
    for (i = 0; i < 2; i++) {
        char **spec = i ? &P.corpus_out_prev : &P.corpus_out, *path = NULL;

        if (*spec && !strncmp(*spec, RUNDIR_PREFIX, strlen(RUNDIR_PREFIX))) {
            if (rundir_input(P.run_dir, *spec, &path, fixtures[nfix], sizeof fixtures[0], werr,
                             sizeof werr)) {
                fprintf(log, "%s: %s\n", me, werr);
                free(ss);
                return 2;
            }
            nfix++;
            *spec = path;
        }
    }
    /* a run directory of its own (runwork.h); the files of the runners
       before it, which emptied work= and used it directly, go */
    if (runwork_open(&rw, P.work, werr, sizeof werr)) {
        fprintf(log, "%s: %s\n", me, werr);
        free(ss);
        return 2;
    }
    clean_fixed_layout(P.work);
    base = P.work;
    P.work = rw.dir;
    if (runwork_space(base, P.min_free, werr, sizeof werr)) {
        fprintf(log, "%s: %s\n", me, werr);
        goto out;
    }
    for (i = 0; i < ntests; i++)
        if ((rc = stage_test(&tests[i], log)))
            goto out;
    rc = 2;
    /* the runs: per test in the order of combos */
    runs = calloc(ntests * TEDAB_NCOMBOS + 1, sizeof *runs);
    queue = calloc(ntests * TEDAB_NCOMBOS + 1, sizeof *queue);
    if (!runs || !queue)
        goto out;
    for (i = 0; i < ntests; i++)
        for (c = 0; c < ncombo_order; c++)
            if (tests[i].combos & (1u << combo_order[c])) {
                runs[nruns].r.test = &tests[i];
                runs[nruns].r.combo = combo_order[c];
                queue[nq++] = nruns++;
            }
    for (i = 0; i < ntests; i++) {
        unsigned cost = 0;

        for (k = 0; k < nruns; k++)
            if (runs[k].r.test == &tests[i])
                cost += (unsigned)tests[i].est;
        if (!P.bugorig && cost > P.budget) {
            fprintf(log, "%s: %s needs ~%u s > budget %u s: shorten the test\n", me,
                    tests[i].name, cost, P.budget);
            goto out;
        }
    }
    fprintf(log, "%s: %zu tests, %zu runs, at most %u sessions at the same time\n", me, ntests,
            nruns, P.parallel);

    /* up to `parallel` sessions at a time: the next one is made from the
       front of the queue as soon as one ends, and a session that has
       ended is evaluated at once; its runs to repeat go to the front of the
       queue.  No free emulator slot while sessions run: the staged session
       is started again every AMIGA_EMULATION_SLOT_RETRY_MS (the slot limit
       is hard) */
    act = calloc(MAXSESSIONS + 1, sizeof *act);
    if (!act)
        goto out;
    while (running || pending || (nq && nsess < MAXSESSIONS)) {
        struct session *s;
        int ended;

        if (!pending && running < P.parallel && nq && nsess < MAXSESSIONS) {
            struct tedab_run *rs;
            char *script, *sp;
            size_t pos = 0, m = take(queue, nq, &pos);

            s = &ss[nsess];
            s->no = ++nsess;
            s->n = m;
            s->ids = malloc(m * sizeof *s->ids);
            rs = calloc(m, sizeof *rs);
            if (!s->ids || !rs) {
                free(rs);
                goto out;
            }
            memcpy(s->ids, queue, m * sizeof *s->ids);
            memmove(queue, queue + m, (nq - m) * sizeof *queue);
            nq -= m;
            for (k = 0; k < m; k++)
                rs[k] = runs[s->ids[k]].r;
            if (stage_session(s->no, rs, m, log)) {
                free(rs);
                goto out;
            }
            script = tedab_session_script(rs, m, P.stack, !gates_before);
            free(rs);
            if (!script || tedab_check_script(script, log)) {
                free(script);
                goto out;
            }
            sp = session_dir(s->no, "vol/session.script");
            if (sp)
                write_file(sp, script, strlen(script));
            free(sp);
            s->script = script;
            pending = s;
            told = 0;
        }
        if (pending) {
            char *vol = session_dir(pending->no, "vol"), *emu = session_dir(pending->no, "emu"),
                 err[300] = "";

            s = pending;
            if (vol && emu && !mkdir_p(emu)) {
                struct amiga_emulation_mount mnt = { TEDAB_VOL, vol, 1 };
                struct amiga_emulation_params ep = { 0 };

                ep.mounts = &mnt;
                ep.nmounts = 1;
                ep.script = s->script;
                ep.timeout = P.timeout;
                ep.work_dir = emu;
                /* the crash check as the runs' scripts say (bug-orig: one run) */
                for (k = 0; k < s->n; k++) {
                    const struct tedab_test *tt = runs[s->ids[k]].r.test;

                    ep.crash_check |= tt->crash_off;
                    ep.end_on_alert |= tt->end_on_alert;
                }
                s->e = amiga_emulation_start(&ep, err, sizeof err);
                started |= s->e != NULL;
            }
            free(vol);
            free(emu);
            if (!s->e && running && amiga_emulation_no_slot()) {
                if (!told++)
                    fprintf(log, "%s: session %03u: %s - waiting for a slot\n", me, s->no, err);
            } else if (!s->e) {
                fprintf(log, "%s: %s - skipped\n", me, err);
                rc = 77;
                goto out;
            } else {
                for (k = 0; k < s->n; k++) {
                    struct run *r = &runs[s->ids[k]];

                    r->session = s->no;
                    r->attempts++;
                    free(r->dir);
                    r->dir = str_printf("%s/s%03u/vol/runs/%s/%s", P.work, s->no,
                                        r->r.test->name, tedab_combo_names[r->r.combo]);
                }
                fprintf(log, "%s: session %03u: %zu runs\n", me, s->no, s->n);
                fflush(log);
                free(s->script);
                s->script = NULL;
                act[s->no - 1] = s->e;
                pending = NULL;
                running++;
                continue;
            }
        }
        /* the next session that ends; none within the time: start again */
        if ((ended = amiga_emulation_wait_any(act, nsess, AMIGA_EMULATION_SLOT_RETRY_MS)) < 0)
            continue;
        s = &ss[ended];
        act[ended] = NULL;
        running--;
        {
            enum amiga_emulation_status st = amiga_emulation_join(s->e);
            char *lp = session_dir(s->no, "vol/session.log"), *gd = session_dir(s->no,
                                                                                "vol/gate/out");
            size_t len, again = 0, nn = 0;
            size_t *next = calloc(s->n, sizeof *next);
            char *text = lp ? (char *)read_file(lp, &len) : NULL;
            struct tedab_run *rs = calloc(s->n, sizeof *rs);
            int *state = calloc(s->n, sizeof *state), *slowed = calloc(s->n, sizeof *slowed);
            double *age = calloc(s->n, sizeof *age);    /* of each run's log, -1 = none */
            int bad = !next || !rs || !state || !slowed || !age;
            int hits340 = 0;        /* runs of this session that hit #340, so far */
            char sname[16];
            struct timespec now;

            /* how long before the session's end each run's log was written */
            clock_gettime(CLOCK_REALTIME, &now);
            for (k = 0; age && k < s->n; k++) {
                char *lg = runs[s->ids[k]].dir ? str_printf("%s/out/log", runs[s->ids[k]].dir)
                                               : NULL;

                age[k] = tedab_log_age(lg, &now);
                free(lg);
            }

            /* the session's @stat line: the combination of its run in the
               bug-orig mode, else the session */
            snprintf(sname, sizeof sname, "s%03u", s->no);
            s->run = s->ids[0];
            statline_session(&s->stat, base,
                             P.bugorig ? tedab_combo_names[runs[s->run].r.combo] : sname, s->e);
            s->stat.runs = (int)s->n;
            amiga_emulation_free(s->e);
            s->e = NULL;
            for (k = 0; rs && k < s->n; k++)
                rs[k] = runs[s->ids[k]].r;
            if (rs && state)
                tedab_session_log(text, rs, s->n, state, &s->events);
            if (gates_before) {
                text_add(&s->gate, "gates: checked before for the whole run (gates_from=%s)\n", P.gates_from);
                s->gates_ok = 1;
            } else
                s->gates_ok = gd ? tedab_eval_gate(gd, &s->gate) : 0;
            for (k = 0; !bad && k < s->n; k++) {
                struct run *r = &runs[s->ids[k]];
                size_t f, d;
                int requeue = 0;

                r->state = state[k];
                r->gates_ok = s->gates_ok;
                r->halted = st == AMIGA_EMULATION_HALT;
                r->crashed = st == AMIGA_EMULATION_CRASH;
                /* the run hit #340 (TED's a0toname, depends on the memory
                   layout), or was skipped because the run it waited for did
                   (tedab_session_waits_for): again, first in a new session.
                   Not with an @command that does not end in @FILE@:
                   teddrive takes the last word of any command for the file
                   argument (tedab_340_again) */
                for (d = k; d && state[d] == TEDAB_SKIPPED; d = tedab_session_waits_for(rs, d))
                    ;
                if ((hit340(r) || (r->state == TEDAB_SKIPPED && hit340(&runs[s->ids[d]])))
                    && tedab_340_again(r->r.test->command, r->attempts)) {
                    fprintf(log, "%s: %s %s: #340 (a0toname), again\n", me, r->r.test->name,
                            tedab_combo_names[r->r.combo]);
                    hits340++;
                    next[nn++] = s->ids[k];
                    again++;
                    continue;
                }
                /* the session's limit cut the run off after earlier runs of
                   the session hit #340: the same layout hits it too, and it
                   waits in teddrive's timeout, so its log does not move
                   (tedab_slow_again).  Again like a #340 run, not TIMEOUT */
                if (tedab_340_cut_again(r->state, st == AMIGA_EMULATION_TIMEOUT, hits340,
                                        r->r.test->command, r->attempts)) {
                    fprintf(log, "%s: %s %s: cut off by the time limit in a session with #340 "
                            "hits (a0toname), again\n", me, r->r.test->name,
                            tedab_combo_names[r->r.combo]);
                    next[nn++] = s->ids[k];
                    again++;
                    continue;
                }
                /* the session's limit hit the run while its log was still
                   being written: a slow host, not a hang (#1022).  Again,
                   once, in a session of its own; the session is slow */
                if (tedab_slow_again(r->state, st == AMIGA_EMULATION_TIMEOUT, age[k], r->slow)) {
                    fprintf(log, "%s: %s %s: slow session: the time limit hit the run while it "
                            "made progress (its log written %.1f s before), again in a session "
                            "of its own\n", me, r->r.test->name, tedab_combo_names[r->r.combo],
                            age[k]);
                    text_add(&s->slow, "%s%s %s (log written %.1f s before the limit)",
                             s->slow.n ? ", " : "", r->r.test->name,
                             tedab_combo_names[r->r.combo], age[k]);
                    r->slow++;
                    r->alone = slowed[k] = 1;
                    next[nn++] = s->ids[k];
                    again++;
                    continue;
                }
                if (r->state != TEDAB_NOTRUN) {
                    r->done = 1;
                    if (r->dir)
                        decode_dumps(r->dir, &fonts, r->r.test->font);
                    continue;
                }
                /* not reached: again if the test's first run in this
                   session was not reached either or is OK, or goes again
                   for a slow session (then with it, alone) */
                for (f = 0; f < s->n && rs[f].test != r->r.test; f++)
                    ;
                if (f == k)
                    requeue = 1;
                else if (slowed[f])
                    requeue = r->alone = 1;
                else {
                    char *ok = str_printf("%s/out/ok", runs[s->ids[f]].dir);

                    requeue = state[f] == TEDAB_NOTRUN || (ok && !access(ok, R_OK));
                    free(ok);
                }
                if (requeue && r->attempts < 2) {
                    next[nn++] = s->ids[k];
                    again++;
                } else
                    r->done = 1;
            }
            /* outside bug-orig: ok if the gates and every run are */
            if (!P.bugorig) {
                int ok = s->gates_ok && !bad;
                char buf[300];

                for (k = 0; ok && k < s->n; k++)
                    ok = !strcmp(state_text(&runs[s->ids[k]], buf, sizeof buf), "OK");
                statline_set(s->stat.verdict, sizeof s->stat.verdict,
                             s->slow.n ? "slow" : ok ? "ok" : "fail");
            }
            fprintf(log, "%s: session %03u: %s%s, gates %s, %zu runs again\n", me, s->no,
                    amiga_emulation_status_name(st), s->slow.n ? " (slow)" : "",
                    s->gates_ok ? "OK" : "FAILED", again);
            /* the runs to repeat go first */
            memmove(queue + nn, queue, nq * sizeof *queue);
            if (nn)
                memcpy(queue, next, nn * sizeof *queue);
            nq += nn;
            free(next);
            free(rs);
            free(state);
            free(slowed);
            free(age);
            free(text);
            free(lp);
            free(gd);
            if (bad)
                goto out;
        }
        fflush(log);
    }
    /* a disk that filled up during the sessions: the files may be cut
       short, no verdict */
    if (runwork_space(base, P.min_free, werr, sizeof werr)) {
        fprintf(log, "%s: %s\n", me, werr);
        goto out;
    }

    /* ------------------------------------------------------ the report */
    for (unsigned w = 0; w < nsess; w++) {
        struct session *s = &ss[w];

        text_add(&rep, "== session s%03u: %s\n%s== gates %s\n", s->no,
                 s->events.p ? s->events.p : "", s->gate.p ? s->gate.p : "",
                 s->gates_ok ? "OK" : "FAILED");
        if (s->slow.n)
            text_add(&rep, "== session s%03u slow: the time limit hit %s: again in a session "
                           "of its own\n", s->no, s->slow.p);
        all_ok &= s->gates_ok;
    }
    {
        size_t npairs = 0, nsame = 0, nfixed = 0, nok = 0, nintended = 0;

        for (i = 0; i < ntests; i++) {
            struct run *tr[TEDAB_NCOMBOS] = { 0 };
            int ok[TEDAB_NCOMBOS] = { 0 }, any = 0;
            struct text exp = { 0 };
            char buf[300];

            for (k = 0; k < nruns; k++)
                if (runs[k].r.test == &tests[i])
                    tr[runs[k].r.combo] = &runs[k];
            text_add(&rep, "%s:", tests[i].name);
            for (c = 0; c < ncombo_order; c++) {
                int cc = combo_order[c];
                struct run *r = tr[cc];
                const char *st;

                if (!r)
                    continue;
                st = state_text(r, buf, sizeof buf);
                if (!strcmp(st, "OK")) {
                    char *staged = str_printf("%s/staged/%s/%s", P.work, tests[i].name,
                                              tests[i].file ? tests[i].file : "");
                    struct tedab_sources src = { tedab_combo_names[cc], staged, P.expect_dir,
                                                 P.corpus_out, P.cd, P.oracle,
                                                 P.corpus_out_prev, (int)P.exe_info };

                    if (tedab_check_expects(&tests[i], r->dir, &src, &exp))
                        st = "FAIL (expectations)";     /* a result OK alone is no pass */
                    else
                        ok[cc] = 1, nok++;
                    free(staged);
                }
                text_add(&rep, "%s %s %s", any++ ? "," : "", tedab_combo_names[cc], st);
                if (!ok[cc])
                    all_ok = 0;
            }
            text_add(&rep, "\n%s", exp.p ? exp.p : "");
            free(exp.p);
            for (k = 0; k < TEDAB_NPAIRS; k++) {
                int a = tedab_pairs[k][0], b = tedab_pairs[k][1], v;
                struct text d = { 0 };

                if (!tr[a] || !tr[b])
                    continue;
                npairs++;
                v = tedab_pair_verdict(&tests[i], k,
                                       tedab_compare_runs(tr[a]->dir, tr[b]->dir,
                                                          tedab_combo_names[a],
                                                          tedab_combo_names[b], &fonts,
                                                          tests[i].font,
                                                          P.exe_info && tedab_pair_mixed(k)
                                                          ? &tests[i] : NULL, &d));
                v = tedab_pair_prev(&P.intended, &tests[i], k, v);
                if (v == TEDAB_PAIR_INTENDED || (b >= TEDAB_PC && v == TEDAB_PAIR_DIFF))
                    text_add(&pdiff, "%sted_ab:%s:%s-%s", pdiff.n ? ";" : "", tests[i].name,
                             tedab_combo_names[a], tedab_combo_names[b]);
                text_add(&rep, "  %s<->%s: %s", tedab_combo_names[a], tedab_combo_names[b],
                         tedab_pair_verdict_name(v));
                if (v == TEDAB_PAIR_FIXED)
                    text_add(&rep, " #%u (differs)", tests[i].fixed[k]);
                else if (v == TEDAB_PAIR_BROKEN)
                    text_add(&rep, " (@fixed-orig #%u: the pair does not differ, stale)",
                             tests[i].fixed[k]);
                text_add(&rep, "\n%s", d.p ? d.p : "");
                free(d.p);
                if (!tedab_pair_passes(v))
                    all_ok = 0;
                else if (v == TEDAB_PAIR_FIXED)
                    nfixed++;
                else if (v == TEDAB_PAIR_INTENDED)
                    nintended++;
                else
                    nsame++;
            }
            if (record)
                record_orig(&tests[i], tr, &rep, &worst);
            else if (P.fixed)
                fixed_verdicts(&tests[i], tr, &rep, &worst);
            else if (P.bugorig)
                bugorig_verdicts(&tests[i], tr, &rep, &worst);
        }
        for (i = 0; i < nknown; i++)
            text_add(&rep, "%s: KNOWN %s\n", known[i].name, known[i].known);
        for (i = 0; i < nnocd; i++)
            text_add(&rep, "%s: NOCD (reads the CD %s, which is missing)\n", nocd[i].name, P.cd);
        /* PREV_INTENDED: a listed case must differ (not judged: only if the
           run was filtered) */
        if (!P.bugorig) {
            size_t cur = 0;
            const char *e;

            while ((e = prevint_stale(&P.intended, "ted_ab", (P.filter && *P.filter) || (P.skip && *P.skip), &cur)) != NULL) {
                text_add(&rep, "STALE %s: intended, but prev does not differ in it\n", e);
                all_ok = 0;
            }
        }
        if (pdiff.n)
            text_add(&rep, "prev differs in: PREV_INTENDED=\"%s\"\n", pdiff.p);
        text_add(&rep, "== %zu tests, %zu runs (%zu OK), %u sessions, %zu comparisons "
                       "(%zu SAME, %zu FIXED, %zu INTENDED), %zu known\n", ntests, nruns, nok,
                 nsess, npairs, nsame, nfixed, nintended, nknown);
    }
    if (rep.bad || write_file(P.report, rep.p, rep.n)) {
        fprintf(log, "%s: cannot write %s\n", me, P.report);
        goto out;
    }
    fwrite(rep.p, 1, rep.n, log);
    rc = P.bugorig ? (worst >= 0 ? worst : 2) : all_ok ? 0 : 1;
out:
    /* the sessions' @stat lines, after the report; bug-orig: the verdict of
       the run in the session that decided it (its last one) */
    for (unsigned w = 0; w < nsess; w++) {
        struct session *s = &ss[w];

        if (!s->stat.test[0])
            continue;
        if (P.bugorig && runs && runs[s->run].session == s->no && runs[s->run].verdict)
            statline_set(s->stat.verdict, sizeof s->stat.verdict, runs[s->run].verdict);
        statline_write(log, &s->stat);
    }
    for (unsigned w = 0; w < nsess; w++) {
        if (ss[w].e) {
            amiga_emulation_join(ss[w].e);
            amiga_emulation_free(ss[w].e);
        }
        free(ss[w].gate.p);
        free(ss[w].events.p);
        free(ss[w].slow.p);
        free(ss[w].ids);
        free(ss[w].script);
    }
    /* a failed run: the fixture data it was judged against stay for a look
       (the cleanup test keeps them), as its own files do; a passed run goes */
    for (size_t f = 0; f < nfix && rc && rc != 77; f++)
        rundir_keep(P.run_dir, fixtures[f]);
    if (rw.fd >= 0) {
        rc = runwork_finish(&rw, started, rc, NULL, NULL, log, me);
        P.work = base;
    }
    free(ss);
    free(act);
    free(queue);
    free(rep.p);
    free(pdiff.p);
    prevint_free(&P.intended);
    return rc;
}

/* run and lint: the pass file, the scripts, then the run or the lint */
int tedab_start(const char *prog, const char *passfile, int lint)
{
    char err[300];
    size_t len;
    char *text;
    int bad;

    me = prog;
    lint_mode = lint;
    if (!(text = (char *)read_file(passfile, &len))) {
        fprintf(stderr, "%s: cannot read %s\n", me, passfile);
        return 2;
    }
    if (parse(text, err, sizeof err)) {
        fprintf(stderr, "%s: %s: %s\n", me, passfile, err);
        return 2;
    }
    free(text);
    if (P.gates_only && !lint)
        return run_gates(stdout);
    bad = load_tests(stdout);
    /* the selected tests of a bug-orig pass are all fixed (fixed=1) or all
       open (orig=); the lint of the directory and the compare of the
       recorded original (record=check) take both */
    for (size_t i = 0; P.bugorig && !lint && !record && i < ntests; i++) {
        if (P.fixed && !tests[i].fixed_bug) {
            printf("%s: fixed=1, but the script has no @fixed-orig #NNN\n", tests[i].name);
            bad++;
        } else if (!P.fixed && tests[i].fixed_bug) {
            printf("%s: @fixed-orig #%u: a fixed test is run with fixed=1 (an open bug has no "
                   "@fixed-orig)\n", tests[i].name, tests[i].fixed_bug);
            bad++;
        }
    }
    if (lint) {
        /* the sources of the T and E/S tests must be there (K: the CD) */
        size_t i;

        for (i = 0; i < ntests; i++) {
            const struct tedab_test *t = &tests[i];
            char *p = t->src_kind == 'T' ? str_printf("%s/%s.bb2", P.corpus_src, t->src_arg)
                      : t->src_kind == 'E' ? str_printf("%s/%s.bas", P.src, t->src_arg)
                      : t->src_kind == 'S' ? str_printf("%s/%s.bb2", P.src, t->src_arg) : NULL;

            if (p && access(p, R_OK)) {
                printf("%s: no %s\n", t->name, p);
                bad++;
            }
            free(p);
            for (size_t k = 0; k < t->nexpects; k++)
                if (!strcmp(t->expects[k].kind, "tok")) {
                    char *q = str_printf("%s/%s.bb2", P.expect_dir, t->expects[k].b);

                    if (q && access(q, R_OK)) {
                        printf("%s: no %s\n", t->name, q);
                        bad++;
                    }
                    free(q);
                }
        }
        printf("%s: %zu tests, %d problems\n", me, ntests, bad);
        return bad ? 1 : 0;
    }
    if (bad) {
        printf("%s: %d problems in the scripts\n", me, bad);
        return 2;
    }
    return run(stdout);
}
