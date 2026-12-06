/*
 * caserun.h - one case of a Blitz test of the BASIC test model (change
 * basic-test-runner; tests/README.md, "Tests that judge themselves"): the
 * cells of one side compiled and run in Amiberry, judged from the result
 * file of the test library and the other observations of the run
 * (corpusrun case, cmd_case.cpp).  The cases of several sources can also
 * run together in shared sessions, a bundle that stores each clean verdict
 * for the case's own test (below, "The bundles"; verdicts.h).
 *
 * The inputs:
 *   - the environment file of the build (testconf.h tc_env, written by
 *     cmake/basic-test-model.cmake): the placeholders of the configuration
 *     and, in its table `runner`, what the runner needs: the compilers
 *     (`blitz2`, `orig195`, `orig210`), the library sets (`cd-deflibs`,
 *     `cd-acidlibs`, `clib-deflibs`, `clib-acidlibs`), `cd-defaultdbug`,
 *     the programs of a session (`ted`, `launcher`, `rcput`, `inject`
 *     for `pad`), the test library (`testlib`, `macros`), the tokeniser
 *     (`tedsrc`, `tokens`, and `bbsrc` for the token list of RWE user
 *     libraries), the RWE user libraries (`rwe-NAME` = "OBJ|REF|VOUT": the
 *     C build, the reference for orig210, the variant's directory with its
 *     acidlibs and deflibs), the work directory `work`, the defaults
 *     `timeout` and `run-hang-after` (seconds);
 *   - the source ID.test.bas and its configuration (testconf.h), the case
 *     and the side.
 *
 * The run: the source is preprocessed (testpp.h), the driver written
 * (testdriver.h) with the result file CORPUS:out/test.res and tokenised
 * (tedsrc tok), and each cell of the side becomes a pass of corpus.h with
 * one configuration (cr_cell_pass: the compiler and libraries of the cell,
 * the test library in blitz2:userlibs/testlib/ - for orig195 also in
 * blitz2:testlib/ -, the run settings), staged in a directory of its own.
 * The cells whose session settings (tc_session_key: the machine, the
 * emulator changes, RTG, the floppies, the mounts, the time limit, the
 * hang check) agree share one emulator session: each cell's directory is
 * the volume CELLk:, `Assign CORPUS: CELLk:` selects it, the compiles of
 * all cells come first, then the runs (the hang check counts from the first
 * run).  A cell with serial=on has a session of its own.  When a session
 * does not end normally, the first cell whose compile or run did not end
 * gets the session's end; the cells behind it run again in a new session.
 *
 * The test-local data (ID.test/, the table data; change
 * basic-test-local-data) are prepared once per run in its directory
 * data/ (a data source preprocessed and tokenised, a .spec made by
 * mktestdata, a copy as it is) and given to each cell by cr_data_pass: the
 * files, the data sources of the cell's build configuration as jobs bNNN of
 * its job list, every other build configuration as a compile part of its
 * own (corpus.h build=, build_job=) before the cell's compile.  The results
 * of the jobs are the query data.FILE of the judge.
 *
 * The verdict (testjudge.h tj_verdict) is the exit status: 0 passed, 1
 * reproduced (an open bug shows as declared), 2 error (a configuration,
 * source or result that cannot be judged), 3 broken, 4 failed, 77 skipped
 * (no emulator, or a file of the side is missing: the CD, the build of
 * blitz2.s).  On the side originals an open bug that shows as declared
 * passes (cr_side_status): exit status 0, the report says "REPRODUCED (as
 * declared, side originals)"; only the side port fails with it.  With
 * require_deviation (a bug-orig test) a test without any declared deviation
 * is broken: it would not show its bug.
 */
#ifndef CASERUN_H
#define CASERUN_H

#include <stddef.h>
#include <stdio.h>
#include "bugorig.h"
#include "corpus.h"
#include "testconf.h"
#include "testdriver.h"
#include "testjudge.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The Amiga names of a run: the program and its result file. */
#define CR_PROGRAM "test"
#define CR_RESULT "CORPUS:out/test.res"
/** @brief What @TESTDATA@ stands for in a test source (the test data a
 *  configuration stages with files = ["data/NAME|@TESTDATA@/NAME"]). */
#define CR_TESTDATA "CORPUS:data"
/** @brief What @TESTDIR@ stands for (printf format, the test id): the
 *  test's own data, the files of ID.test/ (change basic-test-local-data). */
#define CR_TESTDIR "CORPUS:%s.test"

/** @brief What to do. */
struct caserun_opts {
    const char *env;            /* the environment file */
    const char *source;         /* ID.test.bas */
    const char *case_name;      /* NULL: with print_config only */
    int originals;              /* the side with original material */
    int oracle;                 /* the side oracle: the cells of AmiBlitz3's
                                   compiler (change ab3-test-model) */
    int require_deviation;      /* a bug-orig test */
    int print_config;           /* print the effective configuration, run nothing */
    int print_driver;           /* print the driver of the case, run nothing */
    const char *write_driver;   /* write the driver of all cases, tokenised, to
                                   this file (NAME.bb2; its text beside it as
                                   NAME.bas) and run nothing: the build step */
    int prev;                   /* the comparison with the prev build (below) */
    const char *driver;         /* with prev: the driver write_driver wrote */
    const char *test;           /* with prev: the ctest name, the TEST of the
                                   PREV_INTENDED entries; with from_bundle
                                   the case test's name */
    const char *prev_blitz2;    /* with prev: the previous commit's compiler */
    const char *prev_libs;      /* with prev: the directory of its deflibs and
                                   acidlibs */
    const char *const *intended;    /* with prev: the PREV_INTENDED entries (TEST:NAME
                                       of any test, or ON) */
    size_t nintended;
    int notlarger;              /* with prev: the size gate (PREV_NOTLARGER) */
    const char *const *grow;    /* with prev and notlarger: the PREV_GROW entries
                                   (TEST:NAME of any test) */
    size_t ngrow;
    const char *from_bundle;    /* with case_name and test: the bundle that
                                   may have stored the case's verdict (the
                                   served case, below) */
};

/*
 * The comparison with the prev build (prev, CLAUDE.md rule 3; change
 * basic-test-runner D10): the driver of all cases is compiled by this
 * build's compiler and by the previous commit's, once per value of
 * combination of runtime-errors and overflow-check among the cells without
 * original material (the side port), with the other settings of the first
 * such cell: a pass of corpus.h with run=off, the configuration clib (the
 * cell's) and prev|exe:clib.  The compile without runtime error checking
 * is named ID, the one with it ID-runerrs (CR_PREV_RUNERRS); with overflow
 * checking -overflow (CR_PREV_OVERFLOW) is appended (ID-overflow,
 * ID-runerrs-overflow); a PREV_INTENDED entry TEST:NAME names one,
 * and an entry of TEST that names no compile of the test is stale.  The
 * exit status: 0 the same, 1 a difference that is not intended or a stale
 * entry, 2 error (also a test with RWE user libraries: not compared), 77
 * skipped.
 */
#define CR_PREV_RUNERRS "-runerrs"
#define CR_PREV_OVERFLOW "-overflow"
#define CR_PREV_DEBUGINFO "-debuginfo"

/**
 * @brief The pass file text of one compile of the comparison: the cell's
 *        pass (cr_cell_pass, tag clib) without what belongs to a run (the
 *        launcher, rcput, the hang check, serial, runwrap, runargs,
 *        launcherargs, the debugger module, the run from the editor
 *        editrun, the floppies), with run=off,
 *        test=TEST, the configuration prev|exe:TAG after the cell's, the
 *        source (NULL: none, a pass of data sources alone), the work
 *        directory and its report WORK.txt, mask_traps=on
 *        for a job line run=, and the entries of TEST:NAME (or ON) as
 *        intended= lines.
 * @return 0 = ok, -1 = refused (err: a cell pass without a configuration),
 *         -2 = out of memory
 */
int cr_prev_pass(const char *cell_pass, const char *test, const char *name, const char *work, const char *source,
                 const char *prev_blitz2, const char *prev_libs, const char *const *entries, size_t nentries,
                 char **text, char *err, size_t errlen);

/**
 * @brief The data sources of a test in a pass of the comparison (change
 *        basic-test-local-data): per source source=SOURCES[i]|NAMES[i] and
 *        the entries TEST:NAMES[i] (not ON, which cr_prev_pass adds) as
 *        intended= lines.  A data source (the action basic-compile) is
 *        compiled where the driver is, in the pass of its settings of runtime
 *        error and overflow checking (the cell's, or the ones its options
 *        fix; a pass of its own with the settings of the first cell of the
 *        side port if no cell has them), named ID/FILE, with runtime error
 *        checking ID/FILE-runerrs, with overflow checking -overflow appended.
 *        With debug-info = "on" the pass of a data source alone has debug_info=on and
 *        -debuginfo is appended (ID/FILE-debuginfo, -runerrs-overflow-debuginfo ...); a cell
 *        never has debug info.
 * @param text  the lines (malloc'd)
 * @return 0, -2 = out of memory
 */
int cr_prev_data(const char *test, const char *const *sources, const char *const *names, size_t n,
                 const char *const *entries, size_t nentries, char **text);

/**
 * @brief The size gate of a pass of the comparison (PREV_NOTLARGER,
 *        PREV_GROW; tests/README.md "The prev build"): with notlarger the
 *        line notlarger=on and the entries of grow[] that name a compile
 *        of the pass (TEST:DRIVER, DRIVER NULL: none, or TEST:NAMES[i]) as
 *        grow= lines; without it nothing.
 * @param text  the lines (malloc'd)
 * @return 0, -2 = out of memory
 */
int cr_prev_size(const char *test, const char *driver, const char *const *names, size_t n, int notlarger,
                 const char *const *grow, size_t ngrow, char **text);

/**
 * @brief The next entry of test that names none of the compiles names[]
 *        (stale: the test has no such compile).
 * @param cursor  0 at the start
 * @return the entry, NULL = no more
 */
const char *cr_prev_unknown(const char *test, const char *const *names, size_t nnames, const char *const *entries,
                            size_t nentries, size_t *cursor);

/**
 * @brief Run (or show) one case of a test, or with case_name NULL all cases
 *        of the source (below).
 * @param out  the report, the diagnostics, the @stat lines
 * @return the verdict as above
 */
int caserun(const struct caserun_opts *o, FILE *out);

/*
 * The run of all cases of a source (case_name NULL; change
 * basic-test-runner-extension, D1-D4): the driver of a set of cases runs in
 * the cells of the side as the driver of one case does (the same passes and
 * sessions), and each case of the set is judged from its block of the
 * result file, the batch init and the batch cleanup, with the assertions and
 * deviations of its own run (tj_test.cases: the blocks of the other cases
 * of the driver are theirs).  The work directory is ID (ID_originals), each
 * run of a set a directory of its own in it: shared-N, alone-CASE.
 *
 *   - The cases that run on their own from the start (tj_case_alone,
 *     testjudge.h): those
 *     whose assertions or deviations name an observation of the whole
 *     program other than by the defaults, and those that announce a runtime
 *     error; the others share the run.
 *   - A shared run whose cells all ended cleanly (cr_cell_clean) judges
 *     each of its cases; if a cell did not, the case whose block was open at
 *     its end (cr_open_case) runs on its own and the others run again
 *     without it, and with no open block every case of the set runs on its
 *     own.  A set of one case is a run of that case on its own.
 *   - A case judged failed, broken or error in a shared run runs again on
 *     its own, and that verdict counts (cr_plan).
 *
 * The report: per case its block (as for one case, the cells named with the
 * run they were judged from), its verdict line marked " (alone)" when it was
 * judged on its own, a line "case NAME: VERDICT alone (VERDICT2 in the run
 * shared with ...)" when the two verdicts differ, and at the end the line
 * "ID.test.bas: N cases, side SIDE: VERDICT".  The exit status is the worst
 * verdict (cr_verdict_worse) as cr_side_status gives it (on the side
 * originals REPRODUCED passes); a case whose run could not start after
 * others were judged is SKIPPED (CR_SKIPPED); 77 when the side is skipped
 * before any session.
 */

/** @brief The verdict of a case whose run could not start. */
#define CR_SKIPPED 77

/**
 * @brief Whether the verdict a is worse than b, in the order error (2),
 *        broken (3), failed (4), skipped (77), reproduced (1), passed (0).
 */
int cr_verdict_worse(int a, int b);

/** @brief The name of a verdict: PASSED, REPRODUCED, ERROR, BROKEN, FAILED, SKIPPED. */
const char *cr_verdict_name(int v);

/**
 * @brief The exit status of verdict v on a side: the verdict, except that
 *        on the side originals (originals != 0) REPRODUCED is 0 - the
 *        original shows the open bug as declared.
 */
int cr_side_status(int v, int originals);

/**
 * @brief The name of verdict v in the report of a side: cr_verdict_name,
 *        and on the side originals REPRODUCED is "REPRODUCED (as declared,
 *        side originals)".
 */
const char *cr_side_verdict_name(int v, int originals);

/**
 * @brief Whether a cell's program in a shared run ended cleanly: its session
 *        ended (done), it compiled (ok), it showed no requester, its exit
 *        code is 0 (a run from the editor has none: tj_obs.editor_run) and
 *        the result file has the run's end entry without an
 *        incomplete entry before it (the program did not end inside a
 *        block: End in a case, a crash the library's finit survived).
 */
int cr_cell_clean(const struct tj_obs *o);

/**
 * @brief The case whose block is open at the end of a result file (a block
 *        entry of a case without its block end).
 * @param name  its name (cut to namelen)
 * @return 1 = open (name), 0 = none
 */
int cr_open_case(const char *result, size_t len, char *name, size_t namelen);

/*
 * The cells of the side that isolate names (tc_cell_isolated; D5) run every
 * case on its own; the other cells run the shared runs.  A case that a
 * shared run judged clean then runs on its own in the isolated cells, and is
 * judged over all cells of the side: the shared cells from that shared run,
 * the isolated ones from its own run there.  A run on its own (from the
 * start, after an unclean end, the confirmation) runs in every cell of the
 * side, as the case's ctest test does.  Without shared cells (isolate =
 * "on", or every cell named) every case runs on its own.
 */

/** @brief The runs of the plan. */
enum cr_runkind {
    CR_RUN_SHARED,              /* a set of cases in the shared cells */
    CR_RUN_ISOLATED,            /* one case in the isolated cells */
    CR_RUN_ALONE                /* one case on its own in every cell */
};

/** @brief The state of a case in the plan. */
enum cr_cstate {
    CR_C_SHARED,                /* waits for a shared run */
    CR_C_ISOLATED,              /* a shared run ended cleanly: waits for its
                                   run in the isolated cells */
    CR_C_ALONE,                 /* waits for its run on its own */
    CR_C_CONFIRM,               /* judged not passing with a shared run: waits
                                   for its run on its own */
    CR_C_DONE                   /* its verdict counts */
};

/**
 * @brief The plan of the run of all cases: which run comes next, from the
 *        results of the runs before (D3, D5).
 */
struct cr_plan {
    size_t n;                   /* the cases, in the order of the source */
    int isolated;               /* the side has isolated and shared cells */
    int *state;                 /* enum cr_cstate */
    int *verdict;               /* the verdict that counts, -1 none yet */
    int *alone;                 /* the verdict comes from its run on its own */
    int *shared;                /* the verdict with a shared run that its run
                                   on its own replaced, -1 none */
};

/**
 * @brief Start a plan: the cases alone[i] != 0 run on their own, the others
 *        share; isolated: the side has isolated cells besides shared ones.
 * @return 0, -1 = out of memory
 */
int cr_plan_init(struct cr_plan *p, size_t n, const int *alone, int isolated);
void cr_plan_free(struct cr_plan *p);

/**
 * @brief The next run: its kind and its cases set[0..*nset) (set has room
 *        for every case).  The shared cases come first (a single one becomes
 *        a run on its own), then the runs in the isolated cells, then the
 *        runs on their own, each in the order of the source.
 * @return 1 = a run, 0 = every case has its verdict
 */
int cr_plan_next(struct cr_plan *p, size_t *set, size_t *nset, int *kind);

/**
 * @brief A shared run of set[0..nset) that did not end cleanly: open[k] (k
 *        < nopen) is the case open at the end of the k-th cell that did not
 *        end cleanly, or -1 if none was.  The open cases run on their own,
 *        the others of the set again; with a cell without an open case every
 *        case of the set runs on its own.
 */
void cr_plan_unclean(struct cr_plan *p, const size_t *set, size_t nset, const long *open, size_t nopen);

/**
 * @brief A shared run of set[0..nset) that ended cleanly in every cell.
 * @return 1 = judge its cases now; 0 = they wait for their runs in the
 *         isolated cells (CR_C_ISOLATED)
 */
int cr_plan_clean(struct cr_plan *p, const size_t *set, size_t nset);

/**
 * @brief A case judged: v the verdict, alone whether from its run on its
 *        own.  A case judged failed, broken or error with a shared run waits
 *        for its run on its own (CR_C_CONFIRM); any other verdict counts.
 */
void cr_plan_judged(struct cr_plan *p, size_t c, int v, int alone);

/** @brief The worst verdict that counts (cr_verdict_worse); 0 without cases. */
int cr_plan_worst(const struct cr_plan *p);

/**
 * @brief The pass file text (corpus.h) of one cell: configuration TAG,
 *        source the tokenised driver, work= WORK; with editor-run = "on"
 *        editrun=on (the driver runs from the editor, not from the
 *        shell); the debugger module defaultdbug= the setting's, else in a
 *        cell with original material the runner's cd-defaultdbug; the job
 *        lines with @DRIVER@ (TC_DRIVER) replaced by the driver's source on
 *        the cell's volume, CORPUS:src/NAME.bb2 (NAME the base name of
 *        source without .bb2), and @DATA:FILE@ (TC_DATA_PH) by the staged
 *        source of the data source FILE (cr_data_staged).
 *        A cell of compiler = "ab3" or "amiblitz3" (change ab3-test-model)
 *        compiles from the command line (cli=, corpus.h): the source is
 *        its text driver (NAME.ab3, NAME.bb with source-mode = "bb2"); ab3
 *        with the runner's `ab3` (blitz2-ab3) as blitz2:blitz2 (a prev
 *        build's with its ab3cli as blitz2:ab3cli if it has one beside
 *        it), amiblitz3 with AmiBlitz3's compiler of
 *        the tree and the emulator without the JIT (uae=cachesize=0,
 *        #976); both with the default Blitz3: tree (cr_blitz3_pass of the
 *        runner's `ab3-tree`) in the cell's volume.
 * @param tag     the configuration's tag ("c0")
 * @param work    the run directory
 * @param source  the tokenised driver (its name without .bb2 is the
 *                program), the text driver of a cell of ab3 or amiblitz3
 * @param text    the result (malloc'd)
 * @return 0 = ok, -1 = refused (err: a runner value the environment lacks,
 *         pad with runwrap, an RWE library it does not know, a file whose
 *         selector is malformed), -2 = out of memory
 */
int cr_cell_pass(const struct tc_config *conf, const struct tc_matrix *m, size_t cell,
                 const struct tc_env *env, const char *tag, const char *work, const char *source,
                 char **text, char *err, size_t errlen);

/**
 * @brief The pass lines (corpus.h file= and dir=) that stage AmiBlitz3's
 *        default Blitz3: tree in DEST of a volume (change ab3-test-model
 *        D3; the tree Blitz3 of tests/ab3/cli.cmake): from the fetched
 *        AmiBlitz3 directory ab3 the BigLibs BlitzLibs/{baseLibs, utilLibs,
 *        OsLibs, csLibs} and BlitzLibs/Residents/all.res, the test library
 *        testlib as BlitzLibs/UserLibs/testlib.obj, an empty Libs/ (AmiBlitz3
 *        adds Blitz3:Libs to LIBS: without checking it), the includes
 *        Sourcecodes/Includes/ *.ab3; with amiblitz3 also the compiler
 *        Amiblitz3 and Libs/ab3pft.library.  Every pass that needs the tree
 *        takes its lines from here.  A file that is missing stays in the
 *        lines (the pass is skipped when it is staged).
 * @return the lines (malloc'd), NULL = out of memory
 */
char *cr_blitz3_pass(const char *ab3, const char *testlib, int amiblitz3, const char *dest);

/**
 * @brief The pass lines of the test-local data of a cell (change
 *        basic-test-local-data, D3): for a file of copy or mktestdata
 *        file=ID.test/NAME|BUILT; for a data source (basic-compile) whose
 *        build configuration (compiler, libraries, runtime error checking, overflow checking, debug info,
 *        "same" the cell's value) is the cell's a job of the cell's job
 *        list, build_job=-|BUILT|ID.test/NAME, and for every other build
 *        configuration, in the order the data name them, a compile part
 *        build=ID.test/.build-N|BLITZ2|DEFLIBS|ACIDLIBS|on|off|on|off|on|off (N from 1)
 *        with the jobs build_job=ID.test/.build-N|BUILT|ID.test/NAME.
 *        NAME is tc_data_result's; the build_job= lines come in the order
 *        of the data sources, so job bNNN is the NNN-th data source.
 * @param built  per entry of conf->data the host file: the tokenised source
 *               of a data source, the file made by mktestdata, the file of
 *               a copy
 * @param text   the lines (malloc'd)
 * @return 0 = ok, -1 = refused (err: a runner value the environment lacks),
 *         -2 = out of memory
 */
int cr_data_pass(const struct tc_config *conf, const struct tc_matrix *m, size_t cell, const struct tc_env *env,
                 const char *const *built, char **text, char *err, size_t errlen);

/**
 * @brief The staged tokenised source of the data source FILE (basic-compile)
 *        in a cell, from the count of cr_data_pass: CORPUS:src/bNNN.bb2 in
 *        the cell's job list, CORPUS:ID.test/.build-N/src/bNNN.bb2 in a
 *        compile part (NNN its position among the data sources).
 * @return malloc'd, NULL = no such data source or out of memory
 */
char *cr_data_staged(const struct tc_config *conf, const struct tc_matrix *m, size_t cell, const char *file);

/** @brief What a program's output (NAME.run) holds. */
struct cr_run {
    char *output;               /* the lines but the REQUESTER: lines and rc=N */
    char **req;                 /* the REQUESTER: lines (without the prefix) */
    size_t nreq;
    int has_rc;
    long long rc;
};

/** @brief Split a program's output (NULL: not run). 0 = ok, -1 = out of memory. */
int cr_parse_run(const char *run, struct cr_run *r);
void cr_run_free(struct cr_run *r);

/**
 * @brief Inject's report in a program's output: its lines that start with
 *        "inject:", each with its LF ("" if none); the output keeps them.
 * @return the lines (malloc'd), NULL = out of memory
 */
char *cr_inject_lines(const char *output);

/**
 * @brief Whether the program of a cell runs through inject: pad = "on", or
 *        a runwrap whose path is inject (the placeholder INJECT of env, or
 *        its runner value inject).  The query inject of such a cell holds
 *        inject's report (cr_inject_lines), of any other cell it is not
 *        captured.
 */
int cr_cell_inject(const struct tc_config *conf, const struct tc_matrix *m, size_t cell, const struct tc_env *env);

/**
 * @brief Whether the compiler of a cell runs through inject: a wrap whose
 *        path is inject (as for cr_cell_inject).  The query compile.inject
 *        of such a cell holds inject's report in the compiler's output
 *        (cr_inject_lines of CORPUS:out/blitz2.out), of any other cell it is
 *        not captured.
 */
int cr_cell_wrap_inject(const struct tc_config *conf, const struct tc_matrix *m, size_t cell,
                        const struct tc_env *env);

/** @brief The first crash of a cell's session (the crash check,
           amiga_emulation.h): the queries crash.* */
struct cr_crash {
    int crashed;
    unsigned vector;            /* 0: an alert */
    unsigned long alert;        /* 0: an exception */
    int has_address;            /* a bus or address error */
    unsigned long address;
    char task[32];              /* "": not read */
};

/** @brief A cell's run as cr_observe reads it. */
struct cr_cellrun {
    const char *vol;            /* the host directory of its volume CORPUS: */
    const char *session;        /* how its session ended: done, timeout, halt, crash */
    const struct corpus_pass *p;    /* its pass (editrun, the jobs of the data sources) */
    int inject;                 /* the program runs through inject (cr_cell_inject) */
    int wrap_inject;            /* the compiler runs through inject (cr_cell_wrap_inject) */
    const struct cr_crash *crash;   /* the session's first crash, NULL: none (the
                                       queries crash.* not captured) */
};

/** @brief The observation of a cell for the judge (o) and the texts it points to. */
struct cr_obs {
    struct tj_obs o;
    struct cr_run run;
    struct tj_requester *req;
    char *log, *b2, *result, *serial, *compile, *compile_log, *where, *inject, *con, *cinject;
    char *warnings, *warnings_error;   /* compile.warnings, why it cannot be judged */
    struct bugorig_obs bo;
    struct tj_data *data;       /* the compiles of the data sources */
    char **dres;
    size_t ndata;
    struct tj_runout *runs;     /* the output files of the started programs */
    char **rtext;
    size_t nruns;
    struct tj_job *jobs;        /* the named compile jobs */
    size_t njobs;
    char **jtext;               /* their names, blocks and results */
    size_t njtext;
};

/**
 * @brief The observation of a cell from the files of its volume (out/):
 *        the session log and the compiler's output (compile, compile.log;
 *        with wrap_inject compile.inject, inject's lines of blitz2.out), the
 *        result file test.res, the serial data, and the program's run: from
 *        the shell test.run (output, rc, requesters; with inject the
 *        query inject), from the editor (p->editrun) its console test.con
 *        as the output, no exit code and no requesters (tj_obs.editor_run);
 *        the compiles of the data sources and the outputs of the started
 *        programs.  A file that is missing is not captured.
 * @param d     the driver (the compile error in the terms of the source)
 * @param file  the source's name in the report
 * @return 0, -1 = out of memory (cr_obs_free after either)
 */
int cr_observe(const struct cr_cellrun *c, const struct tc_config *conf, const struct tp_source *src,
               const struct tp_driver *d, const char *file, struct cr_obs *ob);
void cr_obs_free(struct cr_obs *ob);

/**
 * @brief The compile result of the driver in the terms of the source:
 *        "error LINE MESSAGE" with LINE the driver's line becomes "error
 *        SLINE MESSAGE" for a line of the source (where, if not NULL, gets
 *        "FILE:SLINE: MESSAGE"), and for a call or a line of the driver's
 *        own text "error driver:LINE MESSAGE" (where: what the line calls).
 *        Any other result is kept.
 * @return the mapped result (malloc'd), NULL = out of memory
 */
char *cr_compile_mapped(const char *result, const struct tp_driver *d, const char *file, char **where);

/**
 * @brief The warnings of the editor path (queries compile.warnings): the
 *        WARNING lines of the block of the job j000 in tedstub's log, read
 *        as "WARNING<TAB>ID<TAB>Warning: line N: TEXT [NAME]" (the entry
 *        "PLACE NAME TEXT", PLACE the line of the test source or
 *        driver:N), "Warning: NAME: K more" ("- NAME K more") and any
 *        other "Warning: TEXT" ("- - TEXT").  NAME is one of
 *        shared/ab3job/warnlist.h.
 * @param list  the entries, each ended by a newline ("" none)
 * @param bad   a line that cannot be read (malloc'd)
 * @return 0, 1 = a line cannot be read (bad), -1 = out of memory
 */
int cr_warnings_editor(const char *block, const struct tp_driver *d, char **list, char **bad);

/**
 * @brief The warnings of the console of blitz2-ab3 (a command-line compile):
 *        the lines "SOURCE: warning: MESSAGE [NAME]" and "SOURCE:LINE:
 *        warning: MESSAGE [NAME]" as the entries of cr_warnings_editor;
 *        SOURCE the driver (the string driver, with or without the
 *        extension of the source) gives PLACE as the editor path (`-`
 *        without a line), another file "SOURCE:LINE" as printed, the session's
 *        volume of the cell (CELLk:) written as the test's CORPUS:.  ANSI's
 *        ESC [ ... m and CR are left out.
 * @return as cr_warnings_editor
 */
int cr_warnings_cli(const char *console, const struct tp_driver *d, const char *driver, char **list, char **bad);

/**
 * @brief The return code of a command-line compile: the last line "rc=N"
 *        of the console.
 * @return 1 = found (*rc), 0 = no rc line, -2 = a line "rc=" that is no
 *         number (bad, malloc'd), -1 = out of memory
 */
int cr_cli_rc(const char *console, long long *rc, char **bad);

/**
 * @brief The compile result of a command-line compile (cli=, change
 *        ab3-test-model D4), in the driver's lines (cr_compile_mapped maps
 *        them): "ok" if the compiler wrote the executable (exe != 0); else
 *        blitz2-ab3's first "FILE:LINE: MESSAGE" of its console output that
 *        is no warning, AmiBlitz3's (amiblitz3 != 0) first "Line LINE:
 *        MESSAGE" (behind its "Compiler Error #K in <FILE>:"; it returns
 *        0 after an error) as "error LINE MESSAGE"; without such a line
 *        "error ? TEXT", TEXT the first line naming an error, else "no
 *        executable".  ANSI's ESC [ ... m are left out.
 * @return malloc'd, NULL = out of memory
 */
char *cr_cli_compile(const char *console, int exe, int amiblitz3);

/**
 * @brief Print the effective configuration of a test: every key of the top
 *        table and every table key with its value and origin (file:line),
 *        the axes and the cells with their side.
 * @return 0, -1 = out of memory
 */
int cr_print_config(FILE *out, const struct tc_config *conf, const struct tc_matrix *m);

/*
 * The bundles (change basic-test-bundle-runner; caserun_bundle): the cases
 * of several sources, each a member with one cell (tj_bundle_case: one
 * cell on the side port, a plain session key), run in shared emulator
 * sessions.  Each member's source is prepared as for its run alone (its
 * own configuration, driver of the one case, pass, in the directory
 * ID__CASE of the bundle's run directory); the cells are grouped by
 * session key in the members' order and cut into chunks of at most
 * CR_BUNDLE_CELLS (cr_bundle_chunks).  A chunk's session has one writable
 * volume BUNDLE: (the directory bundle of the run directory) whatever its
 * number of cells: each cell's staged volume is renamed to bundle/cK
 * before the session and back after it, the script starts with
 * `Assign CELLk: BUNDLE:ck` for every cell (cr_session_script), and the
 * hang check arms on the first cell's run (bundle/c0/out/...).  A session
 * that ends before a cell completed is followed by one for the cells behind
 * it, at most CR_BUNDLE_SESSIONS per chunk (cr_bundle_pending); the cells
 * not reached then are left to their case tests.  Each member is observed
 * and judged as the run of its case alone; a PASSED or REPRODUCED from a
 * cell that ended cleanly (cr_cell_clean) is stored for its case test
 * (verdicts.h), every other member is named with the reason and left to
 * its case test.  The report: per member its block, the verdict line
 * marked " (bundle NAME)", a line "TEST: VERDICT stored" or "TEST: VERDICT
 * not stored (REASON)" ("TEST: not stored (REASON)" for a member not
 * judged), at the end "NAME: N members, M stored".  The @stat lines carry
 * test=NAME and config=sN (the bundle's session), and before each session
 * a line "bundle cell cK: TEST" per cell.  The exit status
 * (cr_bundle_status): 0 when it ran through, whatever its members'
 * verdicts; 77 when no session started (no emulator, no member that can
 * run); 2 on an error of its own (the store cannot be written, a volume
 * that cannot be renamed back, out of memory).
 *
 * The served case (caserun with from_bundle and test): before its run
 * directory, the case test computes the key of its inputs (verdicts.h
 * vstore_key: the source, the configuration files, ID.test/, the
 * environment and the files of [runner], the files its cell's pass stages,
 * the runner, the emulator's inputs) and claims its entry.  A fresh entry
 * of that bundle is printed (the block, "corpusrun case: verdict from the
 * bundle NAME", "@served v=1 test=TEST bundle=NAME"; no @stat line) and its
 * status is the exit status; without one, with a stale one (other inputs),
 * or a malformed one (named) the case runs alone as without the bundle.
 */

/** @brief The cells of a bundle's session at most, and its sessions per chunk. */
#define CR_BUNDLE_CELLS 16
#define CR_BUNDLE_SESSIONS 3
/** @brief The writable volume of a bundle's session. */
#define CR_BUNDLE_VOLUME "BUNDLE"

/** @brief A bundle: its name and its members (the case test, its source as
 *         an absolute path, the case). */
struct cr_bundle {
    const char *env;
    const char *name;
    int require_deviation;
    const char *const *test;
    const char *const *source;
    const char *const *case_name;
    size_t n;
};

/**
 * @brief Run a bundle (above).
 * @return 0, 77, 2 (cr_bundle_status)
 */
int caserun_bundle(const struct cr_bundle *b, FILE *log);

/**
 * @brief The chunks of a bundle's cells: grouped by key (keys[i] of cell i)
 *        in the order of their first cell, each group cut into chunks of
 *        CR_BUNDLE_CELLS in the cells' order.
 * @param chunk  per cell its chunk (0, 1, ...)
 * @return the number of chunks
 */
size_t cr_bundle_chunks(const char *const *keys, size_t n, size_t *chunk);

/**
 * @brief The cells of a chunk's next session: those not done[] (in order),
 *        none once nsessions (the chunk's sessions so far) is
 *        CR_BUNDLE_SESSIONS.
 * @param pending  room for n
 * @return how many
 */
size_t cr_bundle_pending(const int *done, size_t n, size_t nsessions, size_t *pending);

/**
 * @brief A bundle's exit status: 2 with an error of its own, else 0 when a
 *        session started (whatever the members' verdicts), 77 when none did.
 */
int cr_bundle_status(int error, size_t nsessions);

/**
 * @brief Whether a cell's pass may run in a bundle: refused (-1, err naming
 *        the mount) if a mount is named BUNDLE (case ignored).
 */
int cr_bundle_mount_ok(const struct corpus_pass *p, char *err, size_t errlen);

/**
 * @brief The volumes of a session of n cells whose staged volumes are
 *        dirs[i]: without bundle the volumes CELLi: (names[i]), with bundle
 *        the one volume BUNDLE: of the directory bundle, its cell c0.
 * @param vols   room for n
 * @param names  room for n
 * @return the number of volumes
 */
size_t cr_session_volumes(const char *bundle, const char *const *dirs, size_t n, struct corpus_volume *vols,
                          char (*names)[32]);

/**
 * @brief The script of a session of n cells: in a bundle first
 *        `Assign CELLi: BUNDLE:ci` for every cell; then the compile part of
 *        each cell, then the run part of each, each after
 *        `Assign CORPUS: CELLi:`; at the end `Assign CORPUS:`.
 * @return malloc'd, NULL = out of memory
 */
char *cr_session_script(const char *const *compile, const char *const *run, size_t n, int bundle);

/**
 * @brief The next emulator session of a set of n cells: the first cell not
 *        done and every later one not done with its session key
 *        (tc_session_key).  A cell compiled on the host under volamos is done
 *        before the sessions (it is in no group); one that falls back to the
 *        emulator is not, and joins the group of its key.
 * @param keys   the session key of each cell
 * @param done   whether each cell is done
 * @param group  out: the cells of the session (room for n)
 * @return their number, 0 = every cell done
 */
size_t cr_session_group(const char *const *keys, const int *done, size_t n, size_t *group);

#ifdef __cplusplus
}
#endif

#endif
