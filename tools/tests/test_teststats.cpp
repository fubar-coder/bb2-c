// test_teststats - the JUnit reader (lib/teststats/junit.h) and the
// statistics (teststats.h) with JUnit files and @stat lines in memory,
// also malformed files, testcases without name or time and broken @stat
// lines (reported, not counted); served runs (@served) and broken @served
// lines.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <snitch/snitch.hpp>
extern "C" {
#include "junit.h"
#include "testcosts.h"
#include "teststats.h"
}

#define HEAD "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n" \
             "<testsuite name=\"(empty)\" tests=\"4\" timestamp=\"2026-10-31T10:00:00\">\n"
#define TAIL "</testsuite>\n"
#define STAT(cfg, snap, timed, end, verdict) \
    "@stat v=1 test=bug_a config=" cfg " machine=a1200 snapshot=" snap " session=" timed \
    " wait=1.50 timed=" timed " limit=120 end=" end verdict "\n"

/* run 1: bug_a (ref, port REPRODUCED), hang (every session by timeout),
   unit passed, skip skipped */
static const char run1[] =
    HEAD
    "\t<testcase name=\"bug_a\" classname=\"bug_a\" time=\"20.5\" status=\"run\">\n"
    "\t\t<properties><property name=\"LABELS\" value=\"bug-orig\"/></properties>\n"
    "\t\t<system-out>corpus: ref: emulator session\n"
    STAT("ref", "first-save", "5.00", "done", " verdict=reference")
    STAT("port", "restored", "8.00", "done", " verdict=REPRODUCED")
    "a &lt;tag&gt; &amp; &#65;&#x42;\n"
    "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"hang\" classname=\"hang\" time=\"250\" status=\"run\">\n"
    "\t\t<system-out><![CDATA["
    "@stat v=1 test=hang config=ref machine=a500 snapshot=cold session=121 wait=0 timed=120.2 "
    "limit=120 end=timeout verdict=reference\n"
    "@stat v=1 test=hang config=port machine=a500 snapshot=restored session=120.5 wait=3 "
    "timed=120.1 limit=120 end=timeout verdict=REPRODUCED\n"
    "]]></system-out>\n\t</testcase>\n"
    "\t<testcase name=\"unit\" classname=\"unit\" time=\"0.5\" status=\"run\">\n"
    "\t\t<system-out>ok</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"skip\" classname=\"skip\" time=\"0.01\" status=\"notrun\">\n"
    "\t\t<skipped message=\"SKIP_RETURN_CODE=77\"/>\n"
    "\t\t<system-out>skipped</system-out>\n\t</testcase>\n"
    TAIL;

/* run 2: bug_a's port FIXED now (flaky), a broken @stat line; hang the
   same; unit failed (flaky); a second pass of bug_a's test name */
static const char run2[] =
    HEAD
    "<!-- a comment -->\n"
    "\t<testcase name=\"bug_a\" classname=\"bug_a\" time=\"22.5\" status=\"run\">\n"
    "\t\t<system-out>"
    STAT("ref", "restored", "4.00", "done", " verdict=reference")
    STAT("port", "fallback", "10.00", "done", " verdict=FIXED")
    "@stat v=1 test=bug_a config=clib\n"
    "@stat v=1 test=other config=x machine=a1200 snapshot=cold session=2 wait=0 timed=2 "
    "limit=60 end=done\n"
    "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"hang\" classname=\"hang\" time=\"260\" status=\"run\">\n"
    "\t\t<system-out>"
    "@stat v=1 test=hang config=ref machine=a500 snapshot=restored session=121 wait=0 "
    "timed=120.3 limit=120 end=timeout verdict=reference\n"
    "@stat v=1 test=hang config=port machine=a500 snapshot=restored session=121 wait=0 "
    "timed=120.4 limit=120 end=timeout verdict=REPRODUCED\n"
    "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"unit\" classname=\"unit\" time=\"0.7\" status=\"fail\">\n"
    "\t\t<failure message=\"Failed\"/>\n"
    "\t\t<system-out>bad</system-out>\n\t</testcase>\n"
    TAIL;

/* run 3: testcases without name and without time, a time that is no
   number; bug_a with a timeout of its port */
static const char run3[] =
    HEAD
    "\t<testcase classname=\"x\" time=\"1\" status=\"run\"/>\n"
    "\t<testcase name=\"notime\" status=\"run\"/>\n"
    "\t<testcase name=\"badtime\" time=\"soon\" status=\"run\"/>\n"
    "\t<testcase name=\"bug_a\" time=\"130\" status=\"fail\"><failure message=\"Failed\"/>\n"
    "<system-out>"
    STAT("ref", "restored", "6.00", "done", " verdict=reference")
    STAT("port", "restored", "120.00", "timeout", "")
    "</system-out></testcase>\n"
    TAIL;

static char *report(struct teststats *t, double factor, double floor, int tsv)
{
    struct teststats_options o = { factor, floor, tsv };
    char *p = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&p, &n);

    CHECK(f && teststats_report(t, &o, f) == 0);
    if (f)
        fclose(f);
    return p;
}

static int add(struct teststats *t, const char *name, const char *text, char **diag)
{
    size_t n = 0;
    FILE *f;
    int r;

    *diag = NULL;
    f = open_memstream(diag, &n);
    REQUIRE(f != NULL);
    r = teststats_add(t, name, text, strlen(text), f);
    fclose(f);
    return r;
}

/* the line of the report that starts with `start` and contains `has`;
   blanks in a row of the line count as one (the column widths do not
   matter) */
static int has_line(const char *text, const char *start, const char *has)
{
    const char *l = text;

    while (l && *l) {
        const char *e = strchr(l, '\n');
        size_t n = e ? (size_t)(e - l) : strlen(l), i, k = 0;
        char *line = static_cast<char *>(malloc(n + 1));
        int ok;

        for (i = 0; line && i < n; i++)
            if (l[i] != ' ' || !k || line[k - 1] != ' ')
                line[k++] = l[i];
        if (line)
            line[k] = 0;
        ok = line && !strncmp(line, start, strlen(start)) && strstr(line, has);
        free(line);
        if (ok)
            return 1;
        l = e ? e + 1 : NULL;
    }
    return 0;
}

TEST_CASE("teststats: junit reader", "[teststats]")
{
    struct junit_file f;
    char err[200];

    REQUIRE(junit_parse(run1, strlen(run1), &f, err, sizeof err) == 0);
    CHECK(f.ncases == 4 && f.nproblems == 0 && !strcmp(f.timestamp, "2026-10-31T10:00:00"));
    if (f.ncases == 4) {
        CHECK(!strcmp(f.cases[0].name, "bug_a") && f.cases[0].time == 20.5
              && f.cases[0].status == JUNIT_PASSED);
        CHECK(f.cases[0].out && strstr(f.cases[0].out, "a <tag> & AB\n"));
        CHECK(f.cases[1].out && strstr(f.cases[1].out, "end=timeout verdict=REPRODUCED"));
        CHECK(f.cases[3].status == JUNIT_SKIPPED && f.cases[3].out && !strcmp(f.cases[3].out, "skipped"));
    }
    junit_free(&f);
    REQUIRE(junit_parse(run3, strlen(run3), &f, err, sizeof err) == 0);
    CHECK(f.ncases == 1 && f.nproblems == 3 && f.cases[0].status == JUNIT_FAILED);
    CHECK(f.nproblems == 3 && strstr(f.problems[0], "line 3: a testcase without name")
          && strstr(f.problems[1], "notime: no time")
          && strstr(f.problems[2], "badtime: time is not a number"));
    junit_free(&f);

    /* malformed: refused, with the line */
    static const struct { const char *text, *msg; } bad[] = {
        { "", "no element" },
        { "just text", "text outside" },
        { "<testsuite>", "<testsuite> not closed at the end" },
        { "<testsuite><testcase name=\"a\" time=\"1\"></testsuite>", "does not close" },
        { "<testsuite></testcase>", "does not close" },
        { "</testsuite>", "without <testsuite>" },
        { "<testsuite/><testsuite/>", "a second root" },
        { "<testsuite name=\"a></testsuite>", "value of name not closed" },
        { "<testsuite name=a></testsuite>", "not quoted" },
        { "<testsuite name></testsuite>", "without value" },
        { "<testsuite a=\"1\" a=\"2\"></testsuite>", "twice" },
        { "<testsuite a=\"1\"b=\"2\"></testsuite>", "no blank" },
        { "<testsuite a=\"&nbsp;\"></testsuite>", "unknown entity" },
        { "<testsuite>&#xZZ;</testsuite>", "bad character reference" },
        { "<testsuite>&#0;</testsuite>", "out of range" },
        { "<testsuite>&#x110000;</testsuite>", "out of range" },
        { "<testsuite>a & b</testsuite>", "without entity" },
        { "<testsuite a=\"<\"></testsuite>", "'<'" },
        { "<testsuite><!-- open", "comment not closed" },
        { "<testsuite><![CDATA[ open", "CDATA not closed" },
        { "<?xml version=\"1.0\"", "<? not closed" },
        { "<!DOCTYPE x [ <!ENTITY a \"b\"> ]><x/>", "internal subset" },
        { "<testsuite", "not closed" },
        { "<>", "without a name" },
        { "<testsuite>\n\n</x>", "line 3:" },
        { "<testsuite/>trailing", "text outside" },
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; i++) {
        err[0] = 0;
        int r = junit_parse(bad[i].text, strlen(bad[i].text), &f, err, sizeof err);

        INFO("malformed ", i, " (", bad[i].text, "): ", r, ", ", static_cast<const char *>(err));
        CHECK(r == -1 && strstr(err, bad[i].msg));
        CHECK(f.ncases == 0 && f.cases == NULL);
    }
    /* too deep */
    {
        char deep[1000] = "";

        for (int i = 0; i < 70; i++)
            strcat(deep, "<a>");
        CHECK(junit_parse(deep, strlen(deep), &f, err, sizeof err) == -1
              && strstr(err, "too deep"));
    }
    /* a BOM, a DOCTYPE, a <testsuites> root */
    {
        static const char ok[] = "\xEF\xBB\xBF<!DOCTYPE testsuites><testsuites><testsuite>"
                                 "<testcase name=\"x\" time=\"1e1\"/></testsuite></testsuites>";

        CHECK(junit_parse(ok, strlen(ok), &f, err, sizeof err) == 0 && f.ncases == 1
              && f.cases[0].time == 10 && f.cases[0].status == JUNIT_PASSED
              && f.cases[0].out && !strcmp(f.cases[0].out, ""));
        junit_free(&f);
    }
}

TEST_CASE("teststats: report", "[teststats]")
{
    struct teststats *t = teststats_new();
    char *diag, *text;

    REQUIRE(t != NULL);
    CHECK(add(t, "run1.xml", run1, &diag) == 0 && diag && !*diag);
    free(diag);
    CHECK(add(t, "run2.xml", run2, &diag) == 1);
    CHECK(diag && strstr(diag, "run2.xml: testcase bug_a, output line 3: bad @stat line (no "
                         "machine): @stat v=1 test=bug_a config=clib"));
    free(diag);
    CHECK(add(t, "run3.xml", run3, &diag) == 3);
    CHECK(diag && strstr(diag, "run3.xml: line 3: a testcase without name - left out"));
    free(diag);
    CHECK(add(t, "bad.xml", "<testsuite><testcase>", &diag) == -1);
    CHECK(diag && strstr(diag, "bad.xml: line 1: <testcase> not closed at the end - the file "
                         "is left out"));
    free(diag);
    CHECK(teststats_runs(t) == 3);

    text = report(t, 4, 10, 0);
    CHECK(text != NULL);
    if (!text)
        return;
    {
        // the report is shown when one of its checks fails
        INFO(static_cast<const char *>(text));
        /* tests: runs, results (passed, failed, skipped, served), durations */
        CHECK(has_line(text, "bug_a ", " 3 2 1 0 0 20.5 / 22.5 / 130.0"));
        CHECK(has_line(text, "unit ", " 2 1 1 0 0 0.5 / 0.6 / 0.7"));
        CHECK(has_line(text, "skip ", " 1 0 0 1 0 -"));
        /* sessions; a line of another pass (run 2): every config of the test
           with its pass */
        CHECK(has_line(text, "bug_a ", " bug_a:port 3 restored x2, fallback 120.0 120.0 1.5 1 0 120 "
                       "REPRODUCED, FIXED"));
        CHECK(has_line(text, "bug_a ", " bug_a:ref 3 first-save, restored x2 6.0 6.0 1.5 0 0 120 "
                       "reference x3"));
        CHECK(has_line(text, "bug_a ", " other:x 1 cold 2.0 2.0 0.0 0 0 60 -"));
        CHECK(has_line(text, "hang ", " ref 2 cold, restored 121.0 120.3 0.0 2 0 120 reference x2"));
        /* flaky */
        CHECK(has_line(text, "bug_a ", " bug_a:port verdict REPRODUCED, FIXED"));
        CHECK(has_line(text, "bug_a ", " bug_a:port end timeout in some of 3 runs"));
        CHECK(has_line(text, "bug_a ", " ctest result passed 2, failed 1"));
        CHECK(has_line(text, "unit ", " ctest result passed 1, failed 1"));
        CHECK(!has_line(text, "hang ", "verdict"));
        /* limits: max timed of the sessions that ended normally x 4, >= 10 */
        CHECK(has_line(text, "bug_a ", " bug_a:ref 6.0 120 24"));
        CHECK(has_line(text, "bug_a ", " bug_a:port 10.0 120 40 1 of 3 sessions ended by timeout"));
        CHECK(has_line(text, "bug_a ", " other:x 2.0 60 10"));
        CHECK(has_line(text, "bug_a ", " (test) 120 40 the largest of its configs"));
        CHECK(has_line(text, "hang ", " ref - 120 - hangs: every session ended by the time limit "
                       "(sessions 2, runs 2); no data on the last output - no suggestion"));
        CHECK(has_line(text, "hang ", " (test) 120 - every config hangs"));
        /* COST: the median, rounded up */
        CHECK(has_line(text, "bug_a ", " 3 22.5 23"));
        CHECK(has_line(text, "hang ", " 2 255.0 255"));
        CHECK(has_line(text, "unit ", " 2 0.6 1"));
    }
    free(text);

    /* the floor */
    text = report(t, 1, 30, 0);
    CHECK(text && has_line(text, "bug_a ", " bug_a:ref 6.0 120 30"));
    free(text);

    /* TSV */
    text = report(t, 3, 30, 1);
    CHECK(text && has_line(text, "#tests\ttest\truns\tpassed", ""));
    CHECK(text && has_line(text, "limits\tbug_a\tbug_a:port\t10.0\t120\t30\t1 of 3", ""));
    CHECK(text && has_line(text, "cost\tunit\t2\t0.6\t1", ""));
    CHECK(text && !strstr(text, "=="));
    free(text);

    teststats_free(t);

    /* nothing added: empty tables */
    t = teststats_new();
    REQUIRE(t != NULL);
    text = report(t, 3, 30, 0);
    CHECK(text && strstr(text, "0 runs (JUnit files), 0 tests") && strstr(text, "(none)"));
    free(text);
    teststats_free(t);
}

// the measured COST (teststats_costs): warm sessions summed per run, a cold
// one counted as the median warm session of the test, the slot wait not
// counted, the median over the runs; no entry for a test without a warm
// session or without sessions
#define CSTAT(t, snap, s) \
    "@stat v=1 test=" t " config=c machine=a1200 snapshot=" snap " session=" s " wait=9.00 timed=" s \
    " limit=90 end=done\n"
static const char cost_a[] =
    HEAD
    "\t<testcase name=\"t2\" classname=\"t2\" time=\"60\" status=\"run\">\n"
    "\t\t<system-out>" CSTAT("t2", "cold", "40.00") CSTAT("t2", "restored", "1.50") "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"t1\" classname=\"t1\" time=\"9\" status=\"run\">\n"
    "\t\t<system-out>" CSTAT("t1", "restored", "3.00") CSTAT("t1", "restored", "2.00") "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"t3\" classname=\"t3\" time=\"35\" status=\"run\">\n"
    "\t\t<system-out>" CSTAT("t3", "cold", "30.00") "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"t4\" classname=\"t4\" time=\"1\" status=\"run\">\n"
    "\t\t<system-out>no sessions</system-out>\n\t</testcase>\n"
    TAIL;
static const char cost_b[] =
    HEAD
    "\t<testcase name=\"t1\" classname=\"t1\" time=\"30\" status=\"run\">\n"
    "\t\t<system-out>" CSTAT("t1", "restored", "4.00") CSTAT("t1", "first-save", "20.00") "</system-out>\n\t</testcase>\n"
    "\t<testcase name=\"t2\" classname=\"t2\" time=\"5\" status=\"run\">\n"
    "\t\t<system-out>" CSTAT("t2", "restored", "2.50") "</system-out>\n\t</testcase>\n"
    TAIL;

TEST_CASE("teststats: the measured COST", "[teststats]")
{
    struct teststats *t = teststats_new();
    char *diag, *p = NULL;
    size_t n = 0;
    FILE *f;

    REQUIRE(t != NULL);
    CHECK(add(t, "a.xml", cost_a, &diag) == 0);
    free(diag);
    CHECK(add(t, "b.xml", cost_b, &diag) == 0);
    free(diag);
    f = open_memstream(&p, &n);
    REQUIRE(f != NULL);
    CHECK(teststats_costs(t, f) == 0);
    fclose(f);
    // t1: runs 3+2 = 5 and 4 + 3 (the cold one as the median warm session,
    // 3) = 7, median 6; t2: 1.5 + 2.0 (the median of 1.5, 2.5) = 3.5 and
    // 2.5, median 3; t3 cold only, t4 no sessions: none
    CHECK(p && !strcmp(p, "t1 6\nt2 3\n"));
    free(p);
    teststats_free(t);
}

// a compile on the host under volamos (machine=volamos snapshot=host,
// statline_volamos.h): a session of its test without a slot wait, counted
// warm in the measured COST
static const char host_run[] =
    HEAD
    "\t<testcase name=\"T\" classname=\"T\" time=\"1\" status=\"run\">\n"
    "\t\t<system-out>corpus: clib: volamos (host)\n"
    "@stat v=1 test=T config=clib machine=volamos snapshot=host session=0.21 wait=0.00 timed=0.21 limit=90 "
    "end=done verdict=same\n"
    "@stat v=1 test=T config=prev machine=volamos snapshot=host session=0.30 wait=0.00 timed=0.30 limit=90 "
    "end=done verdict=same\n</system-out>\n\t</testcase>\n"
    TAIL;

TEST_CASE("teststats: a host compile", "[teststats]")
{
    struct teststats *t = teststats_new();
    char *diag, *text, *p = NULL;
    size_t n = 0;
    FILE *f;

    REQUIRE(t != NULL);
    CHECK(add(t, "host.xml", host_run, &diag) == 0 && diag && !*diag);
    free(diag);
    text = report(t, 4, 10, 0);
    REQUIRE(text != NULL);
    {
        INFO(static_cast<const char *>(text));
        CHECK(has_line(text, "T ", " clib 1 host 0.2 0.2 0.0 0 0 90 same"));
        CHECK(has_line(text, "T ", " prev 1 host 0.3 0.3 0.0 0 0 90 same"));
    }
    free(text);
    f = open_memstream(&p, &n);
    REQUIRE(f != NULL);
    CHECK(teststats_costs(t, f) == 0);
    fclose(f);
    // warm: 0.21 + 0.30 = 0.51, rounded up to 1
    CHECK(p && !strcmp(p, "T 1\n"));
    free(p);
    teststats_free(t);
}

// served runs (a case test served from its bundle: an @served line, no
// @stat line; basic-test-bundle-key I7) are no runs of the measured COST and
// of the durations; the bundle's @stat lines carry its own name (I8).
// c1 is served in every run, c2 served once and alone twice (2 s, 4 s), the
// bundle has a warm session of 3 s in two runs.
#define SERVED(t) \
    "corpusrun case: verdict from the bundle p_bundle_1\n@served v=1 test=" t " bundle=p_bundle_1\n"
#define CASE(name, time, out) \
    "\t<testcase name=\"" name "\" classname=\"" name "\" time=\"" time "\" status=\"run\">\n" \
    "\t\t<system-out>" out "</system-out>\n\t</testcase>\n"
static const char served_a[] =
    HEAD
    CASE("p_bundle_1", "40", "bundle cell c1: c1\n" CSTAT("p_bundle_1", "restored", "3.00"))
    CASE("c1", "0.05", SERVED("c1"))
    CASE("c2", "0.05", SERVED("c2"))
    TAIL;
static const char served_b[] =
    HEAD
    CASE("p_bundle_1", "41", CSTAT("p_bundle_1", "restored", "3.00"))
    CASE("c1", "0.04", SERVED("c1"))
    CASE("c2", "12", CSTAT("c2", "restored", "2.00"))
    TAIL;
static const char served_c[] =
    HEAD
    CASE("c1", "0.06", "@served v=1 test=c1 bundle=p_bundle_1 later=key\n")
    CASE("c2", "14", CSTAT("c2", "restored", "4.00"))
    TAIL;

static char *costs_of(struct teststats *t, const struct tcosts *previous, size_t *left_out)
{
    char *p = NULL;
    size_t n = 0;
    FILE *f = open_memstream(&p, &n);

    REQUIRE(f != NULL);
    CHECK(teststats_costs_previous(t, previous, f, left_out) == 0);
    fclose(f);
    return p;
}

TEST_CASE("teststats: served runs", "[teststats]")
{
    struct teststats *t = teststats_new();
    struct tcosts prev = {};
    char err[300], *diag, *p;
    size_t left = 99;

    REQUIRE(t != NULL);
    CHECK(add(t, "a.xml", served_a, &diag) == 0);
    CHECK(diag && !*diag);
    free(diag);
    CHECK(add(t, "b.xml", served_b, &diag) == 0);
    free(diag);
    CHECK(add(t, "c.xml", served_c, &diag) == 0);
    CHECK(diag && !*diag);
    free(diag);

    // without the previous file c1 gets no line and is counted as left out;
    // c2 the median of its two runs alone, the bundle its own entry
    p = costs_of(t, NULL, &left);
    CHECK(p && !strcmp(p, "c2 3\np_bundle_1 3\n"));
    CHECK(left == 1);
    free(p);
    p = NULL;
    {
        size_t n = 0;
        FILE *f = open_memstream(&p, &n);

        REQUIRE(f != NULL);
        CHECK(teststats_costs(t, f) == 0);
        fclose(f);
        CHECK(p && !strcmp(p, "c2 3\np_bundle_1 3\n"));
        free(p);
    }

    // with it c1 keeps its entry; c2's measurement wins over its old one,
    // an entry of a test not in the runs is not written
    REQUIRE(tcosts_parse("prev", "c1 2\nc2 9\nzz 5\n", 1, &prev, err, sizeof err) == 0);
    p = costs_of(t, &prev, &left);
    CHECK(p && !strcmp(p, "c1 2\nc2 3\np_bundle_1 3\n"));
    CHECK(left == 0);
    free(p);
    tcosts_free(&prev);

    // a previous file without c1: no line, left out
    REQUIRE(tcosts_parse("prev", "c2 9\n", 1, &prev, err, sizeof err) == 0);
    p = costs_of(t, &prev, &left);
    CHECK(p && !strcmp(p, "c2 3\np_bundle_1 3\n"));
    CHECK(left == 1);
    free(p);
    tcosts_free(&prev);

    // the statistics: served runs counted, not in the durations nor the COST
    p = report(t, 3, 30, 1);
    CHECK(p != NULL);
    if (p) {
        INFO(static_cast<const char *>(p));
        CHECK(has_line(p, "#tests\ttest\truns\tpassed\tfailed\tskipped\tserved\tmin/median/max", ""));
        CHECK(has_line(p, "tests\tc1\t3\t3\t0\t0\t3\t-", ""));
        CHECK(has_line(p, "tests\tc2\t3\t3\t0\t0\t1\t12.0 / 13.0 / 14.0", ""));
        CHECK(has_line(p, "tests\tp_bundle_1\t2\t2\t0\t0\t0\t40.0 / 40.5 / 41.0", ""));
        CHECK(has_line(p, "cost\tc2\t3\t13.0\t13", ""));
        CHECK(has_line(p, "cost\tp_bundle_1\t2\t40.5\t41", ""));
        CHECK(!strstr(p, "cost\tc1\t"));
    }
    free(p);
    p = report(t, 3, 30, 0);
    CHECK(p && strstr(p, "== Tests: runs and durations (seconds; served runs not counted)"));
    CHECK(p && has_line(p, "c2 ", " 3 3 0 0 1 12.0 / 13.0 / 14.0"));
    free(p);
    teststats_free(t);
}

// a broken @served line is reported and left out (the run counts as not
// served), the rest of the file counts; a line that only starts with the
// tag is no @served line
static const char served_bad[] =
    HEAD
    CASE("m", "9",
         "@served v=1 test=m\n"
         "@served v=2 test=m bundle=b\n"
         "@served v=1 test=m bundle=b bundle=c\n"
         "@served v=1 test=m bundle=\n"
         "@served v=1 test=m bundle=a&lt;b\n"
         "@served v=1  test=m bundle=b\n"
         "@served\n"
         "@servedx v=1 test=m bundle=b\n"
         CSTAT("m", "restored", "5.00"))
    TAIL;

TEST_CASE("teststats: a broken @served line", "[teststats]")
{
    struct teststats *t = teststats_new();
    char *diag, *p;
    size_t left = 99;

    REQUIRE(t != NULL);
    CHECK(add(t, "bad.xml", served_bad, &diag) == 7);
    REQUIRE(diag != NULL);
    INFO(static_cast<const char *>(diag));
    CHECK(strstr(diag, "bad.xml: testcase m, output line 1: bad @served line (the key bundle is missing): "
                       "@served v=1 test=m\n"));
    CHECK(strstr(diag, "output line 2: bad @served line (version 2, not 1)"));
    CHECK(strstr(diag, "output line 3: bad @served line (the key bundle twice)"));
    CHECK(strstr(diag, "output line 4: bad @served line (an empty value of bundle)"));
    CHECK(strstr(diag, "output line 5: bad @served line (a character that is not allowed in the value of bundle)"));
    CHECK(strstr(diag, "output line 6: bad @served line (a field is KEY=VALUE: \"\")"));
    CHECK(strstr(diag, "output line 7: bad @served line (the key v is missing)"));
    CHECK(!strstr(diag, "output line 8"));
    free(diag);
    p = costs_of(t, NULL, &left);
    CHECK(p && !strcmp(p, "m 5\n"));
    CHECK(left == 0);
    free(p);
    p = report(t, 3, 30, 1);
    CHECK(p && has_line(p, "tests\tm\t1\t1\t0\t0\t0\t9.0 / 9.0 / 9.0", ""));
    free(p);
    teststats_free(t);
}

TEST_CASE("teststats: the file of the measured COST", "[teststats]")
{
    struct tcosts c = {}, d = {};
    char err[300];
    char *p = NULL;
    size_t n = 0;
    FILE *f;

    CHECK(tcosts_parse("c.txt", "# a comment\n\nalpha 5\nbeta_1 12\ngamma.x-y 1\n", 1, &c, err, sizeof err) == 0);
    REQUIRE(c.n == 3);
    CHECK(tcosts_find(&c, "beta_1") && tcosts_find(&c, "beta_1")->cost == 12 && tcosts_find(&c, "beta_1")->line == 4);
    CHECK(!tcosts_find(&c, "beta"));
    // merged: a refreshed entry replaces, a new one is added in order, the others stay
    CHECK(tcosts_parse("m", "delta 3\nalpha 9\n", 0, &d, err, sizeof err) == 0);
    CHECK(tcosts_merge(&c, &d) == 0);
    f = open_memstream(&p, &n);
    REQUIRE(f != NULL);
    CHECK(tcosts_write(f, &c) == 0);
    fclose(f);
    REQUIRE(p != NULL);
    CHECK(strstr(p, "\nalpha 9\nbeta_1 12\ndelta 3\ngamma.x-y 1\n") != NULL);
    {
        // what it writes it reads
        struct tcosts e = {};

        CHECK(tcosts_parse("w", p, 1, &e, err, sizeof err) == 0);
        CHECK(e.n == 4);
        tcosts_free(&e);
    }
    free(p);
    tcosts_free(&c);
    tcosts_free(&d);
    // broken input, each naming file and line
    const struct {
        const char *text, *want;
    } bad[] = {
        { "alpha\n", "c.txt:1: a line is \"NAME COST\"" },
        { "alpha 0\n", "c.txt:1: a line is" },
        { "alpha 1.5\n", "c.txt:1: a line is" },
        { "# x\nal pha 3\n", "c.txt:2: a line is" },
        { "alpha 3 \n", "c.txt:1: a line is" },
        { "alpha 3\nalpha 4\n", "c.txt:2: alpha a second time (line 1)" },
        { "beta 3\nalpha 4\n", "c.txt:2: alpha after beta: the file is sorted by name" },
    };
    for (const auto &b : bad) {
        INFO(b.text);
        CHECK(tcosts_parse("c.txt", b.text, 1, &c, err, sizeof err) == -1);
        CHECK(strstr(err, b.want) != nullptr);
        if (!strstr(err, b.want))
            fprintf(stderr, "message: %s\n", err);
    }
    CHECK(tcosts_parse("m", "alpha 3\nalpha 4\n", 0, &c, err, sizeof err) == -1);
    CHECK(strstr(err, "alpha twice") != nullptr);
    CHECK(tcosts_load("/no/such/test-costs.txt", &c, err, sizeof err) == -1);
    CHECK(strstr(err, "cannot read") != nullptr);
}

// crashes (end=crash, the crash check): counted apart from the timeouts,
// not counted for the suggested limit; a broken crash= value is reported
// and its line left out, the rest counted.  The first line is the
// example of tests/README.md, "Test statistics".
static const char crashes[] =
    HEAD
    "\t<testcase name=\"compiler_constdiv_byte\" time=\"9.5\" status=\"run\">\n"
    "<system-out>"
    "@stat v=1 test=compiler-constdiv-byte config=ref machine=a1200 snapshot=restored session=4.12 "
    "wait=0.00 timed=4.11 limit=30 end=crash crash=V5 verdict=REPRODUCED\n"
    "@stat v=1 test=compiler-constdiv-byte config=port machine=a1200 snapshot=restored session=1.50 "
    "wait=0.00 timed=1.50 limit=30 end=done verdict=FIXED\n"
    "@stat v=1 test=compiler-constdiv-byte config=port machine=a1200 snapshot=restored session=5.00 "
    "wait=0.00 timed=5.00 limit=30 end=crash crash=A81000005\n"
    "@stat v=1 test=compiler-constdiv-byte config=port machine=a1200 snapshot=restored session=31 "
    "wait=0.00 timed=30.20 limit=30 end=timeout crash=A0100000F\n"
    "@stat v=1 test=compiler-constdiv-byte config=ref machine=a1200 snapshot=restored session=4 "
    "wait=0.00 timed=4 limit=30 end=crash crash=V1\n"
    "</system-out></testcase>\n"
    TAIL;

TEST_CASE("teststats: crashes", "[teststats]")
{
    struct teststats *t = teststats_new();
    char *diag, *text;

    REQUIRE(t != NULL);
    CHECK(add(t, "crash.xml", crashes, &diag) == 1);
    CHECK(diag && strstr(diag, "crash.xml: testcase compiler_constdiv_byte, output line 5: bad @stat "
                         "line (crash: not V and a vector or A and 8 hex digits)"));
    free(diag);
    text = report(t, 3, 10, 0);
    REQUIRE(text != NULL);
    {
        INFO(static_cast<const char *>(text));
        /* sessions: timeouts, crashes */
        CHECK(has_line(text, "compiler_constdiv_byte ", " ref 1 restored 4.1 4.1 0.0 0 1 30 REPRODUCED"));
        CHECK(has_line(text, "compiler_constdiv_byte ", " port 3 restored x3 31.0 30.2 0.0 1 1 30 FIXED"));
        /* limits: crashes not counted */
        CHECK(has_line(text, "compiler_constdiv_byte ", " ref - 30 - crashes: every session ended by the "
                       "crash check (sessions 1, runs 1) - no suggestion"));
        CHECK(has_line(text, "compiler_constdiv_byte ", " port 1.5 30 10 1 of 3 sessions ended by timeout, "
                       "1 by crash (not counted)"));
    }
    free(text);
    teststats_free(t);
}
