// test_tedab - the TED A/B runner without emulator (runner/tedab.h):
// directives, lint, option block, requester sequence, session script,
// session log, oracle lookup.  From bb2 ted-c/tests/tools/test_tedab.py.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <sys/stat.h>
#include <unistd.h>
#include <snitch/snitch.hpp>
extern "C" {
#include "tedab.h"
}

namespace {

std::string lint(const char *text, int *n = nullptr)
{
    char *buf = nullptr;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    int k = tedab_lint(text, m);

    fclose(m);
    std::string s(buf ? buf : "");
    free(buf);
    if (n)
        *n = k;
    return s;
}

struct Test {
    tedab_test t{};
    int rc;
    char err[300] = "";

    Test(const char *text, const char *name = "x") { rc = tedab_test_parse(name, text, &t, err, sizeof err); }
    ~Test() { tedab_test_free(&t); }
};

std::vector<std::string> requesters(const char *log)
{
    size_t n;
    char **l = tedab_requesters(log, &n);
    std::vector<std::string> v;

    for (size_t i = 0; i < n; i++)
        v.emplace_back(l[i]);
    tedab_free_lines(l);
    return v;
}

}  // namespace

TEST_CASE("directives", "[test]")
{
    Test a("; @source T t01_int\n; @roundtrip\n; @expect absent t01_int.bb2.xtra\n"
           "; @xtra norunerr\n; @est 4\n; @combos R5 Cc\ntimeout 10\n");
    REQUIRE(a.rc == 0);
    CHECK(a.t.src_kind == 'T');
    CHECK(std::string(a.t.file) == "t01_int.bb2");
    CHECK(a.t.norunerr == 1);
    CHECK(a.t.est == 4);
    CHECK(a.t.combos == ((1u << TEDAB_R5) | (1u << TEDAB_CC)));
    // @roundtrip's expectations first
    REQUIRE(a.t.nexpects == 3);
    CHECK(std::string(a.t.expects[0].kind) == "same");
    CHECK(std::string(a.t.expects[1].kind) == "bak");
    CHECK(std::string(a.t.expects[1].a) == "t01_int.bb2.bak");
    CHECK(std::string(a.t.expects[2].kind) == "absent");

    Test k("; @source K internet/demos/memo.bb2\n; @expect tedsave memo.bb2 internet/demos/memo.bb2\n");
    REQUIRE(k.rc == 0);
    CHECK(std::string(k.t.file) == "memo.bb2");
    CHECK(k.t.combos == ((1u << TEDAB_NCOMBOS) - 1));   // every combination the pass names

    Test none("; @source none\n; @nofiles\n");
    REQUIRE(none.rc == 0);
    CHECK(none.t.file == nullptr);

    // a comment that mentions an @word in text is no directive
    Test text("; @source T t01_int\n; original, @roundtrip), .bak\n; @nofiles\n");
    REQUIRE(text.rc == 0);
    CHECK(text.t.roundtrip == 0);
    CHECK(text.t.known == nullptr);

    // @known keeps the rest of the line as its reason
    Test kn("; @source none\n; @nofiles\n; @known KNOWN-BOTH (28.10.2026): 513 rows\r\n");
    REQUIRE(kn.rc == 0);
    CHECK(std::string(kn.t.known) == "KNOWN-BOTH (28.10.2026): 513 rows");
}

TEST_CASE("directives refused", "[test]")
{
    CHECK(Test("; @roundtrip\n").rc == -1);                                // no @source
    CHECK(Test("; @source T t01_int\n").rc == -1);                         // OK alone is no pass
    CHECK(Test("; @source T t01_int\n; @expect same\n").rc == -1);         // arity
    CHECK(Test("; @source T t01_int\n; @expect equals a b\n").rc == -1);   // bb2's kind, gone
    CHECK(Test("; @source T t01_int\n; @nofiles\n; @combos R5 X9\n").rc == -1);
    CHECK(Test("; @source Q x\n; @nofiles\n").rc == -1);
    CHECK(Test("; @source none\n; @roundtrip\n").rc == -1);                // nothing to compare
    CHECK(Test("; @source T a\n; @nofiles\n; @opts nosuch=1\n").rc == -1);
    CHECK(Test("; @source none\n; @nofiles\n; @known\n").rc == -1);    // no reason
    Test t("; @source T a\n; @nofiles\n; @font 7\n");
    CHECK(t.rc == -1);
    CHECK(std::string(t.err).find("@font") != std::string::npos);
}

TEST_CASE("the tests that read the CD", "[test]")
{
    // left out of a pass without the CD: @source K and @expect cd
    Test k("; @source K internet/demos/memo.bb2\n; @nofiles\n");
    Test e("; @source T t01_int\n; @expect cd a.bb2 internet/a.bb2\n");
    Test t("; @source T t01_int\n; @roundtrip\n");
    Test n("; @source none\n; @nofiles\n");
    REQUIRE((k.rc == 0 && e.rc == 0 && t.rc == 0 && n.rc == 0));
    CHECK(tedab_needs_cd(&k.t) == 1);
    CHECK(tedab_needs_cd(&e.t) == 1);
    CHECK(tedab_needs_cd(&t.t) == 0);
    CHECK(tedab_needs_cd(&n.t) == 0);
}

TEST_CASE("@fixed-orig: the directive", "[fixed]")
{
    CHECK(tedab_pair("R5-Cc") == 0);
    CHECK(tedab_pair("Cc-Pc") == 1);      // the prev build's combination
    CHECK(tedab_combo("R5") == TEDAB_R5);
    CHECK(tedab_combo("Cc") == TEDAB_CC);
    CHECK(tedab_combo("Pc") == TEDAB_PC);
    CHECK(tedab_combo("C5") == -1);         // no crossed combinations
    CHECK(tedab_combo("Rc") == -1);
    CHECK(tedab_combo("P5") == -1);
    CHECK(tedab_pair("Pc-Cc") == -1);       // the pairs as the report names them
    CHECK(tedab_pair("C5-Cc") == -1);
    CHECK(tedab_pair("R5-Pc") == -1);       // not compared
    CHECK(tedab_pair("R5") == -1);

    Test a("; @source none\n; @nofiles\n; @fixed-orig #123 R5-Cc\n");
    REQUIRE(a.rc == 0);
    CHECK(a.t.fixed[0] == 123u);
    CHECK(a.t.fixed[1] == 0u);

    Test none("; @source none\n; @nofiles\n");
    REQUIRE(none.rc == 0);
    for (int k = 0; k < TEDAB_NPAIRS; k++)
        CHECK(none.t.fixed[k] == 0u);

    // a fix of TED shows in the comparison with the previous commit
    Test p("; @source none\n; @nofiles\n; @combos Cc Pc\n; @fixed-orig #5 Cc-Pc\n");
    REQUIRE(p.rc == 0);
    CHECK(p.t.fixed[1] == 5u);

    // the named pair's combinations must run
    CHECK(Test("; @source none\n; @nofiles\n; @combos R5 Cc\n; @fixed-orig #1 R5-Cc\n").rc == 0);
}

TEST_CASE("@fixed-orig: refused", "[fixed]")
{
    auto refused = [](const char *directive, const char *msg) {
        std::string s = std::string("; @source none\n; @nofiles\n") + directive + "\n";
        Test t(s.c_str());

        CHECK(t.rc == -1);
        CHECK(std::string(t.err).find(msg) != std::string::npos);
    };

    refused("; @fixed-orig", "@fixed-orig #NNN PAIR");
    refused("; @fixed-orig #123", "@fixed-orig #NNN PAIR");             // no pair
    refused("; @fixed-orig 123 R5-Cc", "@fixed-orig #NNN PAIR");        // no #
    refused("; @fixed-orig #0 R5-Cc", "@fixed-orig #NNN PAIR");
    refused("; @fixed-orig #012 R5-Cc", "@fixed-orig #NNN PAIR");       // leading zero
    refused("; @fixed-orig #12a R5-Cc", "@fixed-orig #NNN PAIR");
    refused("; @fixed-orig #R5-Cc", "@fixed-orig #NNN PAIR");
    refused("; @fixed-orig #12 R5Cc", "R5Cc is no compared pair");
    refused("; @fixed-orig #12 Cc-R5", "Cc-R5 is no compared pair");
    refused("; @fixed-orig #12 R5-Pc", "R5-Pc is no compared pair");
    refused("; @fixed-orig #12 R5-C5", "R5-C5 is no compared pair");     // crossed pairs
    refused("; @fixed-orig #12 Rc-Cc", "Rc-Cc is no compared pair");
    refused("; @fixed-orig #12 C5-P5", "C5-P5 is no compared pair");
    refused("; @combos Cc\n; @fixed-orig #12 Cc-Pc", "the pair is never compared");
    refused("; @fixed-orig #12 R5-Cc R5-Cc", "pair R5-Cc named twice");
    refused("; @fixed-orig #12 R5-Cc\n; @fixed-orig #13 R5-Cc", "pair R5-Cc named twice");
    refused("; @combos Cc\n; @fixed-orig #12 R5-Cc", "the pair is never compared");
    // the old name of the directive: refused with the new one
    refused("; @fixed #12 R5-Cc", "@fixed is now @fixed-orig (@fixed-orig #NNN PAIR...)");
    refused("; @fixed", "@fixed is now @fixed-orig");
    // a word that only begins with the name is text, as before
    CHECK(Test("; @source none\n; @nofiles\n; @fixed-origin #12 R5-Cc\n").rc == 0);
}

TEST_CASE("@fixed-orig: verdict of a pair", "[fixed]")
{
    Test t("; @source none\n; @nofiles\n; @fixed-orig #123 R5-Cc\n");
    REQUIRE(t.rc == 0);

    // the named pair: it must differ; the same is BROKEN (stale)
    CHECK(tedab_pair_verdict(&t.t, 0, 1) == TEDAB_PAIR_FIXED);
    CHECK(tedab_pair_verdict(&t.t, 0, 0) == TEDAB_PAIR_BROKEN);
    CHECK(tedab_pair_verdict(&t.t, 0, -1) == TEDAB_PAIR_FAIL);
    CHECK(tedab_pair_passes(TEDAB_PAIR_FIXED));
    CHECK_FALSE(tedab_pair_passes(TEDAB_PAIR_BROKEN));
    CHECK_FALSE(tedab_pair_passes(TEDAB_PAIR_FAIL));
    CHECK(std::string(tedab_pair_verdict_name(TEDAB_PAIR_BROKEN)) == "BROKEN");
    CHECK(std::string(tedab_pair_verdict_name(TEDAB_PAIR_FIXED)) == "FIXED");
    // the other pairs stay as they are: the same passes, a difference fails
    for (int k = 1; k < TEDAB_NPAIRS; k++) {
        CHECK(tedab_pair_verdict(&t.t, k, 0) == TEDAB_PAIR_SAME);
        CHECK(tedab_pair_verdict(&t.t, k, 1) == TEDAB_PAIR_DIFF);
        CHECK(tedab_pair_verdict(&t.t, k, -1) == TEDAB_PAIR_FAIL);
    }
    CHECK(tedab_pair_passes(TEDAB_PAIR_SAME));
    CHECK_FALSE(tedab_pair_passes(TEDAB_PAIR_DIFF));
}

TEST_CASE("PREV_INTENDED: verdict of a pair with the prev build", "[prev]")
{
    Test t("; @source none\n; @nofiles\n", "open");
    REQUIRE(t.rc == 0);
    const int r5cc = tedab_pair("R5-Cc"), ccpc = tedab_pair("Cc-Pc");
    REQUIRE(r5cc >= 0);
    REQUIRE(ccpc >= 0);
    char err[300];

    // no entry: a difference stays DIFF (fails), the same stays SAME
    {
        prevint pi{};
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_DIFF);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_SAME) == TEDAB_PAIR_SAME);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_FAIL) == TEDAB_PAIR_FAIL);
        prevint_free(&pi);
    }
    // the case listed: the pair may differ, INTENDED passes; R5-Cc is no prev pair and stays
    {
        prevint pi{};
        REQUIRE(prevint_add(&pi, "ted_ab:open", err, sizeof err) == 0);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_INTENDED);
        CHECK(tedab_pair_passes(TEDAB_PAIR_INTENDED));
        CHECK(std::string(tedab_pair_verdict_name(TEDAB_PAIR_INTENDED)) == "INTENDED");
        CHECK(tedab_pair_prev(&pi, &t.t, r5cc, TEDAB_PAIR_SAME) == TEDAB_PAIR_SAME);
        size_t cur = 0;
        CHECK(prevint_stale(&pi, "ted_ab", 0, &cur) == nullptr);
        prevint_free(&pi);
    }
    // the case listed, but the pair is the same: stale
    {
        prevint pi{};
        REQUIRE(prevint_add(&pi, "ted_ab:open", err, sizeof err) == 0);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_SAME) == TEDAB_PAIR_SAME);
        size_t cur = 0;
        CHECK(std::string(prevint_stale(&pi, "ted_ab", 0, &cur)) == "ted_ab:open");
        prevint_free(&pi);
    }
    // the pair listed; R5-Cc still fails; another case is not listed
    {
        prevint pi{};
        REQUIRE(prevint_add(&pi, "ted_ab:open:Cc-Pc", err, sizeof err) == 0);
        CHECK(tedab_pair_prev(&pi, &t.t, r5cc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_DIFF);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_INTENDED);
        Test other("; @source none\n; @nofiles\n", "save");
        CHECK(tedab_pair_prev(&pi, &other.t, ccpc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_DIFF);
        prevint_free(&pi);
    }
    // ON allows every difference; a pair that is not a prev pair is left alone
    {
        prevint pi{};
        REQUIRE(prevint_add(&pi, "ON", err, sizeof err) == 0);
        CHECK(tedab_pair_prev(&pi, &t.t, ccpc, TEDAB_PAIR_DIFF) == TEDAB_PAIR_INTENDED);
        CHECK(tedab_pair_prev(&pi, &t.t, tedab_pair("R5-Cc"), TEDAB_PAIR_DIFF) == TEDAB_PAIR_DIFF);
        prevint_free(&pi);
    }
}

// two run directories compared as the runner does: a script whose named pair
// does not differ comes out BROKEN, one that differs FIXED
TEST_CASE("@fixed-orig: stale pair of two runs", "[fixed]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string d(dir);
    auto put = [&](const std::string &name, const std::string &data) {
        FILE *f = fopen((d + "/" + name).c_str(), "wb");
        fwrite(data.data(), 1, data.size(), f);
        fclose(f);
    };
    for (const char *c : { "R5", "Cc" }) {
        mkdir((d + "/" + c).c_str(), 0755);
        mkdir((d + "/" + c + "/out").c_str(), 0755);
        mkdir((d + "/" + c + "/work").c_str(), 0755);
        put(std::string(c) + "/out/result", "OK\n");
        put(std::string(c) + "/out/stdout", "rc=0\n");
        put(std::string(c) + "/out/log", "step 1\n");
        put(std::string(c) + "/work/a.bb2", "same\n");
    }
    Test t("; @source none\n; @nofiles\n; @combos R5 Cc\n; @fixed-orig #123 R5-Cc\n");
    REQUIRE(t.rc == 0);
    auto verdict = [&] {
        text out = {};
        int v = tedab_compare_runs((d + "/R5").c_str(), (d + "/Cc").c_str(), "R5", "Cc", nullptr,
                                   8, nullptr, &out);
        free(out.p);
        return tedab_pair_verdict(&t.t, tedab_pair("R5-Cc"), v);
    };

    CHECK(verdict() == TEDAB_PAIR_BROKEN);
    put("Cc/work/a.bb2", "fixed\n");
    CHECK(verdict() == TEDAB_PAIR_FIXED);
    for (const char *c : { "R5", "Cc" }) {
        for (const char *f : { "/out/result", "/out/stdout", "/out/log", "/work/a.bb2" })
            remove((d + "/" + c + f).c_str());
        rmdir((d + "/" + c + "/out").c_str());
        rmdir((d + "/" + c + "/work").c_str());
        rmdir((d + "/" + c).c_str());
    }
    rmdir(dir);
}

TEST_CASE("lint", "[lint]")
{
    int n;

    CHECK(lint("; comment\ntimeout 10\nwait req \"OKEE DOKEE\"\ngad 1\nkey $45 1\n"
               "menu 0 2\nfreq ok \"TEDRUN:work/a.bb2\"\nexpectfail wait exit\nlog\n", &n) == "");
    CHECK(n == 0);
    CHECK(lint("frob 1\n", &n) == "line 1: unknown command frob\n");
    CHECK(lint("wait\n", &n) == "line 1: unknown wait (none)\n");
    CHECK(lint("wait screen 1\n", &n) == "line 1: wait screen: 1 arguments\n");
    CHECK(lint("menu 1\n", &n) == "line 1: menu: 1 arguments\n");
    CHECK(lint("freq maybe\n", &n) == "line 1: freq ok|cancel\n");
    CHECK(lint("freq ok \"a.bb2\"\n", &n).find("relative name without PATH") != std::string::npos);
    CHECK(lint("freq ok \"a\" \"TEDRUN:work\"\n", &n) == "");
    CHECK(lint("gad x\n", &n) == "line 1: gad: bad number 'x'\n");
    CHECK(lint("toggle 8\n", &n) == "");
    CHECK(lint("toggle x\n", &n) == "line 1: toggle: bad number 'x'\n");
    CHECK(lint("toggle\n", &n) == "line 1: toggle: 0 arguments\n");
    CHECK(lint("cli \"Rename blitz2:acidlibs blitz2:x\"\n", &n) == "");
    CHECK(lint("cli\n", &n) == "line 1: cli: 0 arguments\n");
    CHECK(lint("key 4G\n", &n) == "line 1: key: bad number '4G'\n");
    CHECK(lint("key 45\nmenu $1 2\n", &n) == "");     // key: hex, "$" = hex
    CHECK(lint("click 100 40\ndrag 8 20 64 44\nsmudge 320 120\n", &n) == "");
    CHECK(lint("click 100\n", &n) == "line 1: click: 1 arguments\n");
    CHECK(lint("drag 1 2 3\n", &n) == "line 1: drag: 3 arguments\n");
    CHECK(lint("smudge x 1\n", &n) == "line 1: smudge: bad number 'x'\n");
    CHECK(lint("vprop 7 189\n", &n) == "");
    CHECK(lint("vprop 7\n", &n) == "line 1: vprop: 1 arguments\n");
    CHECK(lint("vprop 7 x\n", &n) == "line 1: vprop: bad number 'x'\n");
    // the commands for a busy TED (post, wreq, wgad)
    CHECK(lint("post menu 4 0\nwreq \"STOP!\"\nwgad 1\nwreq \"!PANIC!\" \"x\"\nwin \"T\"\n", &n) == "");
    CHECK(lint("post menu 4 0 1\n", &n) == "");
    CHECK(lint("post menu 4\n", &n) == "line 1: post: 2 arguments\n");
    CHECK(lint("post gad 1 2\n", &n) == "line 1: post menu M I [S]\n");
    CHECK(lint("post menu 4 x\n", &n) == "line 1: post: bad number 'x'\n");
    CHECK(lint("gadgets\n", &n) == "");
    CHECK(lint("gadgets 1\n", &n) == "line 1: gadgets: 1 arguments\n");
    CHECK(lint("wreq\n", &n) == "line 1: wreq: 0 arguments\n");
    CHECK(lint("wgad\n", &n) == "line 1: wgad: 0 arguments\n");
    CHECK(lint("wnew \"T\"\n", &n) == "");
    CHECK(lint("wnew\n", &n) == "line 1: wnew: 0 arguments\n");
    CHECK(lint("wpress 1\n", &n) == "");
    CHECK(lint("wpress x\n", &n) == "line 1: wpress: bad number 'x'\n");
    CHECK(lint("wgad x\n", &n) == "line 1: wgad: bad number 'x'\n");
    CHECK(lint("expectfail\n", &n) == "line 1: expectfail without command\n");
    std::string longline = "type \"" + std::string(290, 'a') + "\"\n";
    CHECK(lint(longline.c_str(), &n).find("longer than 290") != std::string::npos);
}

TEST_CASE("option block", "[opts]")
{
    uint8_t o[50];
    char err[200];

    REQUIRE(tedab_opts_file("", o, err, sizeof err) == 0);
    // fonthite 8, fonthite2 7, fontmul 1280 ...
    CHECK(o[0] == 0);
    CHECK(o[1] == 8);
    CHECK(o[3] == 7);
    CHECK(o[4] == 0x05);
    CHECK(o[5] == 0x00);
    CHECK(o[23] == 2);              // tabstop
    CHECK(o[24 * 2 + 1] == 0);      // the last word
    CHECK(o[12 * 2 + 1] == 8);      // palette
    REQUIRE(tedab_opts_file("fonthite=6,fonthite2=5,fontmul=960", o, err, sizeof err) == 0);
    CHECK(o[1] == 6);
    CHECK(o[3] == 5);
    CHECK(((o[4] << 8) | o[5]) == 960);
    CHECK(tedab_opts_file("tabstop=x", o, err, sizeof err) == -1);
    CHECK(tedab_opts_file("tab=1", o, err, sizeof err) == -1);
    CHECK(std::string(err) == "unknown option field tab");
}

TEST_CASE("requesters", "[log]")
{
    const char *log =
        "step 1 wait req \"OKEE DOKEE\"\n"
        "window new #1 main \"\" pos 0,12 size 640,497 flags $0 gadgets 2\n"
        "  gadget id 1 type $00000001 pos 1,2 size 104,12 \"Main\"\n"
        "window new #2 requester \"Blitz Basic 2\" pos 10,20 size 300,80 flags $0 gadgets 2\n"
        "  gadget id 1 type $00000001 flags $0 size 104,12 \" OKEE DOKEE \"\n"
        "  gadget id 2 type $00000004 flags $0 size -10,12 \"name\" buffer \"x\"\n"
        "step 2 gad 1\n"
        "window new #3 requester \"a \" pos x\" pos 1,1 size 1,1 gadgets 0\n";
    auto v = requesters(log);

    REQUIRE(v.size() == 2);
    CHECK(v[0] == "requester Blitz Basic 2 1:OKEE DOKEE 2:name");
    CHECK(v[1] == "requester a \" pos x");
    CHECK(requesters("").empty());
}

TEST_CASE("session script", "[script]")
{
    Test a("; @source T t01_int\n; @roundtrip\n", "01a-rt-t01");
    Test b("; @source none\n; @nofiles\n", "00-start");
    REQUIRE(a.rc == 0);
    REQUIRE(b.rc == 0);
    tedab_run runs[3] = { { &a.t, TEDAB_R5 }, { &a.t, TEDAB_CC }, { &b.t, TEDAB_R5 } };
    char *s = tedab_session_script(runs, 3, 40000, 1);

    REQUIRE(s != nullptr);
    std::string sc(s);
    CHECK(sc.find("If EXISTS TEDAB:booted\n") == 0);
    CHECK(sc.find("  Stack 40000\n") != std::string::npos);
    CHECK(sc.find("  TEDAB:tools/tedprobe TEDAB:gate/out/gate0.txt d >NIL:\n") != std::string::npos);
    CHECK(sc.find("TEDAB:tools/reqtrap TEDAB:tools/teddrive TEDAB:tests/01a-rt-t01.drv TEDRUN:out/ "
                  "blitz2:blitz2 TEDRUN:work/t01_int.bb2 >TEDRUN:out/stdout\n") != std::string::npos);
    CHECK(sc.find("TEDAB:tests/00-start.drv TEDRUN:out/ blitz2:blitz2 >TEDRUN:out/stdout\n")
          != std::string::npos);
    // the other combination needs the test's first one, the next test the
    // session's first run
    CHECK(sc.find("If EXISTS TEDAB:runs/01a-rt-t01/R5/out/ok\n") != std::string::npos);
    CHECK(sc.find("skipped (01a-rt-t01 R5 not OK)") != std::string::npos);
    CHECK(sc.find("Assign blitz2: TEDAB:combo/Cc/blitz2\n") != std::string::npos);
    CHECK(sc.find("TEDAB:gate/out/gr. TEDAB:tools/teddrivetest rescue >TEDAB:gate/out/gr.stdout")
          != std::string::npos);

    char *buf = nullptr;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    CHECK(tedab_check_script(s, m) == 0);
    fclose(m);
    free(buf);
    free(s);
}

TEST_CASE("session waits for", "[script]")
{
    // as session 011 of a run that hit #340: 28-long R5 first, then the
    // other combinations, then the next test
    Test a("; @source none\n; @nofiles\n", "28-long");
    Test b("; @source none\n; @nofiles\n", "29-cmp-t02_float");
    tedab_run runs[5] = { { &a.t, TEDAB_R5 }, { &a.t, TEDAB_CC }, { &a.t, TEDAB_PC },
                          { &b.t, TEDAB_R5 }, { &b.t, TEDAB_CC } };

    CHECK(tedab_session_waits_for(runs, 0) == 0);
    CHECK(tedab_session_waits_for(runs, 1) == 0);
    CHECK(tedab_session_waits_for(runs, 2) == 0);
    CHECK(tedab_session_waits_for(runs, 3) == 0);   // a new test: the session's first
    CHECK(tedab_session_waits_for(runs, 4) == 3);   // its reference

    // the script says the same
    char *s = tedab_session_script(runs, 5, 40000, 1);
    REQUIRE(s != nullptr);
    std::string sc(s);
    CHECK(sc.find("RUN 29-cmp-t02_float R5 skipped (28-long R5 not OK)") != std::string::npos);
    CHECK(sc.find("RUN 29-cmp-t02_float Cc skipped (29-cmp-t02_float R5 not OK)")
          != std::string::npos);
    free(s);
}

TEST_CASE("script check", "[script]")
{
    char *buf = nullptr;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    std::string lng = "Echo " + std::string(260, 'x') + "\n";

    CHECK(tedab_check_script("If A\n  If B\n  EndIf\n", m) == 1);
    CHECK(tedab_check_script("EndIf\n", m) == 1);
    CHECK(tedab_check_script(lng.c_str(), m) == 1);
    CHECK(tedab_check_script("IfX\nEndIfY\n", m) == 0);    // other words
    fclose(m);
    CHECK(std::string(buf).find("script: 1 If without EndIf") != std::string::npos);
    CHECK(std::string(buf).find("EndIf without If") != std::string::npos);
    free(buf);
}

TEST_CASE("session log", "[log]")
{
    Test a("; @source none\n; @nofiles\n", "00-start");
    Test b("; @source none\n; @nofiles\n", "02-type");
    tedab_run runs[4] = { { &a.t, TEDAB_R5 }, { &a.t, TEDAB_CC }, { &b.t, TEDAB_R5 },
                          { &b.t, TEDAB_CC } };
    int st[4];
    text ev{};

    CHECK(tedab_session_log("SESSION start\nGATE0 OK\nGATED OK\nRUN 00-start R5 start\n"
                            "RUN 00-start R5 end\nRUN 00-start Cc start\n"
                            "RUN 02-type R5 skipped (00-start R5 not OK)\n", runs, 4, st, &ev) == 4);
    CHECK(st[0] == TEDAB_ENDED);
    CHECK(st[1] == TEDAB_STARTED);
    CHECK(st[2] == TEDAB_SKIPPED);
    CHECK(st[3] == TEDAB_NOTRUN);
    CHECK(std::string(ev.p) == "SESSION start, GATE0 OK, GATED OK");
    free(ev.p);
}

TEST_CASE("oracle", "[files]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string p = std::string(dir) + "/m.sha256";
    std::string h(64, 'a');
    FILE *f = fopen(p.c_str(), "w");

    REQUIRE(f != nullptr);
    fprintf(f, "%s  detok/INTERNET/MEMO.BB2\n%s  save/INTERNET/MEMO.BB2X\n", std::string(64, 'b').c_str(),
            std::string(64, 'c').c_str());
    fprintf(f, "%s  save/INTERNET/MEMO.BB2\n", h.c_str());
    // a note row: the port's hash, the note behind a tab
    fprintf(f, "%s  save/X/FIXED.BB2\t#12: fixed (TED 1.1: %s)\n", std::string(64, 'd').c_str(),
            std::string(64, 'e').c_str());
    fclose(f);
    char hex[65];
    REQUIRE(tedab_oracle_hash(p.c_str(), "internet/memo.bb2", hex) == 0);
    CHECK(std::string(hex) == h);
    CHECK(tedab_oracle_hash(p.c_str(), "internet/memo", hex) == -1);
    REQUIRE(tedab_oracle_hash(p.c_str(), "x/fixed.bb2", hex) == 0);
    CHECK(std::string(hex) == std::string(64, 'd'));
    CHECK(tedab_oracle_hash(p.c_str(), "x/fixed", hex) == -1);
    // resolve without case
    std::string sub = std::string(dir) + "/SUB";
    mkdir(sub.c_str(), 0755);
    char *r = tedab_resolve(dir, "sub");
    REQUIRE(r != nullptr);
    CHECK(std::string(r) == sub);
    free(r);
    CHECK(tedab_resolve(dir, "sub/m.sha256") == nullptr);
    r = tedab_resolve(dir, "M.SHA256");
    REQUIRE(r != nullptr);
    CHECK(std::string(r) == p);
    free(r);
    CHECK(tedab_resolve(dir, "nosuch") == nullptr);
    remove(p.c_str());
    rmdir(sub.c_str());
    rmdir(dir);
}

TEST_CASE("postfix", "[postfix]")
{
    auto pf = [](const char *s) { return tedab_postfix(s, strlen(s)); };

    CHECK(pf("freq ok \"a\" \"TEDRUN:work\"") == 0);
    CHECK(pf("freq ok \"a\" \"TEDRUN:work\"  ; @ignore compilewindow") == 1);
    CHECK(pf("freq ok \"a\" \"TEDRUN:work\" ;@ignore   compilewindow \r") == 1);
    CHECK(pf("gad 1 ; a plain comment") == 0);
    CHECK(pf("gad 1 ; @ignore everything") == -1);
    CHECK(pf("gad 1 ; @unless compilewindow") == -1);
    CHECK(pf("type \"x ; @ignore compilewindow\"") == 0);      // inside the string
    CHECK(pf("type \"a\\\"b ; @frob\"") == 0);                   // escaped quote
    CHECK(pf("key 45;@ignore compilewindow") == 0);             // not at a word start

    int n;
    CHECK(lint("freq ok \"a\" \"TEDRUN:work\"  ; @ignore compilewindow\n", &n) == "");
    CHECK(lint("gad 1 ; @frob\n", &n) == "line 1: unknown postfix (only ; @ignore compilewindow)\n");
    CHECK(lint("; @frob directive lines are no commands\n", &n) == "");
}

TEST_CASE("requesters: compile window", "[log]")
{
    const char *log =
        "step 7 t=0.90: timeout 30\n"
        "  ok t=0.90\n"
        "step 8 t=0.90: freq ok \"t01_int\" \"TEDRUN:work\"  ; @ignore compilewindow\n"
        "window closed #3 \"Name of Executable to create\"\n"
        "window new #4 requester \"\" pos 202,225 size 220,59 flags $0 gadgets 1\n"
        "  gadget id 1 type $00000001 flags $0 size 60,12 \"STOP!\"\n"
        "window closed #4 \"\"\n"
        "window new #5 requester \"\" pos 202,225 size 220,59 flags $0 gadgets 1\n"
        "  gadget id 1 type $00000001 flags $0 size 60,12 \"OKAY\"\n"
        "step 9 t=1.18: timeout 10\n"
        "window new #6 requester \"\" pos 202,225 size 220,59 flags $0 gadgets 1\n"
        "  gadget id 1 type $00000001 flags $0 size 60,12 \"STOP!\"\n";
    auto v = requesters(log);

    // the compile window counts outside the marked step, other requesters always
    REQUIRE(v.size() == 2);
    CHECK(v[0] == "requester  1:OKAY");
    CHECK(v[1] == "requester  1:STOP!");
}

TEST_CASE("requesters: file requester lines", "[log]")
{
    // the requester as the window's first scan saw it: early (no line yet),
    // or later (two lines linked); the file lines (id 0) are left out, so
    // both give the same sequence (#1021)
    const char *head =
        "step 5 t=0.50: menu 0 4\n"
        "window new #3 requester \"Name of Executable to create\" pos 0,0 size 1,1 flags $0 "
        "gadgets 3\n"
        "  gadget id 1 type $00000001 flags $0 act $0 pos 1,1 size 60,12 \"OK\"\n"
        "  gadget id 2 type $00000001 flags $0 act $0 pos 1,1 size 60,12 \"Cancel\"\n";
    std::string early = std::string(head) +
        "step 6 t=0.60: wait freq \"Name of Executable to create\"\n"
        "freq list \"Name of Executable to create\" 2\n"
        "  line \"t08_tokquirk.bb2            \"\n"
        "  line \"t08_tokquirk.bb2.xtra       \"\n"
        "  ok t=0.70\n";
    std::string late = std::string(head) +
        "  gadget id 0 type $00000001 flags $0 act $0 pos 1,30 size 200,8 \"t08_tokquirk.bb2   \"\n"
        "  gadget id 0 type $00000001 flags $0 act $0 pos 1,38 size 200,8 \"t08_tokquirk.bb2.xtra\"\n"
        "  gadget id 10 type $00000004 flags $0 act $0 pos 1,1 size 60,12 \"\" buffer \"\"\n"
        "step 6 t=0.60: wait freq \"Name of Executable to create\"\n"
        "freq list \"Name of Executable to create\" 2\n"
        "  line \"t08_tokquirk.bb2            \"\n"
        "  line \"t08_tokquirk.bb2.xtra       \"\n"
        "  ok t=0.70\n";
    auto a = requesters(early.c_str());
    auto b = requesters(late.c_str());

    REQUIRE(a.size() == 2);
    CHECK(a[0] == "requester Name of Executable to create 1:OK 2:Cancel");
    CHECK(a[1] == "files Name of Executable to create \"t08_tokquirk.bb2\" "
                  "\"t08_tokquirk.bb2.xtra\"");
    REQUIRE(b.size() == 2);
    CHECK(b[0] == "requester Name of Executable to create 1:OK 2:Cancel 10:");
    CHECK(b[1] == a[1]);

    // the list at wait freq is compared: another list, an empty one and a
    // line without its closing quote (left out) differ from it
    std::string other = std::string(head) +
        "freq list \"Name of Executable to create\" 1\n"
        "  line \"<DIR> sub\"\n";
    auto c = requesters(other.c_str());
    REQUIRE(c.size() == 2);
    CHECK(c[1] == "files Name of Executable to create \"<DIR> sub\"");
    auto d = requesters("freq list \"Load\" 0\n  line \"x\n");
    REQUIRE(d.size() == 1);
    CHECK(d[0] == "files Load");
    // the main window is no requester: not in the sequence, id 0 or not
    auto e = requesters("window new #1 main \"\" pos 0,0 size 1,1 flags $0 gadgets 1\n"
                        "  gadget id 0 type $00000001 pos 1,2 size 104,12 \"Main\"\n");
    CHECK(e.empty());
}

TEST_CASE("#340 again", "[run]")
{
    // blitz2:blitz2 FILE (no @command) and a command that ends in @FILE@
    // (the file argument is known): again, up to TEDAB_340_ATTEMPTS sessions
    CHECK(tedab_340_again(nullptr, 1) == 1);
    CHECK(tedab_340_again(nullptr, TEDAB_340_ATTEMPTS - 1) == 1);
    CHECK(tedab_340_again("TEDAB:tools/inject pad blitz2:blitz2 @FILE@", 1) == 1);
    CHECK(tedab_340_again("@FILE@", 1) == 1);
    CHECK(tedab_340_again("blitz2:ted @FILE@  ", 1) == 1);
    // the attempts used up
    CHECK(tedab_340_again(nullptr, TEDAB_340_ATTEMPTS) == 0);
    CHECK(tedab_340_again("TEDAB:tools/inject pad blitz2:blitz2 @FILE@", TEDAB_340_ATTEMPTS) == 0);
    // commands whose last word is not the file: teddrive's file argument
    // is not the file TED opens, no retry
    CHECK(tedab_340_again("Execute TEDRUN:work/run.script", 1) == 0);
    CHECK(tedab_340_again("TEDAB:tools/inject wbfrontfail blitz2:ted", 1) == 0);
    CHECK(tedab_340_again("blitz2:ted @FILE@ extra", 1) == 0);
    CHECK(tedab_340_again("blitz2:ted x@FILE@", 1) == 0);
    CHECK(tedab_340_again("", 1) == 0);
}

TEST_CASE("#340 cut off by the limit", "[run]")
{
    const char *cmd = "TEDAB:tools/inject pad blitz2:blitz2 @FILE@";

    // a started run the limit cut off, after earlier hits of the session:
    // again, with the rules of tedab_340_again
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 1, nullptr, 1) == 1);
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 4, cmd, TEDAB_340_ATTEMPTS - 1) == 1);
    // no hit before it in the session: TIMEOUT stays (or tedab_slow_again)
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 0, nullptr, 1) == 0);
    // not cut off by the limit, or not a started run
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 0, 1, nullptr, 1) == 0);
    CHECK(tedab_340_cut_again(TEDAB_ENDED, 1, 1, nullptr, 1) == 0);
    CHECK(tedab_340_cut_again(TEDAB_NOTRUN, 1, 1, nullptr, 1) == 0);
    CHECK(tedab_340_cut_again(TEDAB_SKIPPED, 1, 1, nullptr, 1) == 0);
    // the attempts used up, a command whose last word is not the file
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 1, nullptr, TEDAB_340_ATTEMPTS) == 0);
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 1, cmd, TEDAB_340_ATTEMPTS) == 0);
    CHECK(tedab_340_cut_again(TEDAB_STARTED, 1, 1, "Execute TEDRUN:work/run.script", 1) == 0);
}

TEST_CASE("slow session", "[run]")
{
    // the limit hit a started run whose log was just written: again, once
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, 1.0, 0) == 1);
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, 0.0, 0) == 1);
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, TEDAB_PROGRESS_SEC, 0) == 1);
    // a log that stood still (a hang), no log, the second time: TIMEOUT
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, TEDAB_PROGRESS_SEC + 0.5, 0) == 0);
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, -1, 0) == 0);
    CHECK(tedab_slow_again(TEDAB_STARTED, 1, 1.0, 1) == 0);
    // not cut off by the limit: a halted CPU, a run that ended or was not
    // reached
    CHECK(tedab_slow_again(TEDAB_STARTED, 0, 1.0, 0) == 0);
    CHECK(tedab_slow_again(TEDAB_ENDED, 1, 1.0, 0) == 0);
    CHECK(tedab_slow_again(TEDAB_NOTRUN, 1, 1.0, 0) == 0);

    // the age of a log: from its modification time
    char path[] = "test_tedab_log_XXXXXX";
    int fd = mkstemp(path);
    REQUIRE(fd >= 0);
    close(fd);
    struct stat st;
    REQUIRE(stat(path, &st) == 0);
    struct timespec now = st.st_mtim;
    now.tv_sec += 3;
    CHECK(tedab_log_age(path, &now) > 2.99);
    CHECK(tedab_log_age(path, &now) < 3.01);
    unlink(path);
    CHECK(tedab_log_age(path, &now) == -1);
    CHECK(tedab_log_age(nullptr, &now) == -1);
}

TEST_CASE("bug-orig directives", "[bugorig]")
{
    // @file with escapes (also \x00), repeated lines append; @source F,
    // @command as it is; the quoted @expect kinds
    Test a("; @file bo.bb2 \"x\\x00\\xdd\\x82\\ta\"\n; @file bo.bb2 \"\\x00\"\n"
           "; @source F bo.bb2\n; @command TEDAB:tools/inject track blitz2:ted @FILE@\n"
           "; @expect data bo.bb2 \"x\\x00\"\n; @expect data bo.bb2 \"\\\"q\\\" b\"\n"
           "; @expect stdout \"inject: rc=0\"\n; @expect noscreen joined \"\\xc2\\xb7loop\"\n"
           "; @expect nolog \"window new\"\ntimeout 10\n");
    REQUIRE(a.rc == 0);
    CHECK(a.t.src_kind == 'F');
    CHECK(std::string(a.t.file) == "bo.bb2");
    CHECK(std::string(a.t.command) == "TEDAB:tools/inject track blitz2:ted @FILE@");
    REQUIRE(a.t.nfiles == 1);
    CHECK(std::string((const char *)a.t.files[0].data, a.t.files[0].len)
          == std::string("x\0\xdd\x82\ta\0", 7));
    REQUIRE(a.t.nexpects == 4);
    CHECK(std::string(a.t.expects[0].kind) == "data");
    CHECK(std::string((const char *)a.t.expects[0].data, a.t.expects[0].len)
          == std::string("x\0\"q\" b", 7));
    CHECK(std::string(a.t.expects[1].kind) == "stdout");
    CHECK(std::string((const char *)a.t.expects[1].data) == "inject: rc=0");
    CHECK(std::string(a.t.expects[2].a) == "joined");
    CHECK(std::string((const char *)a.t.expects[2].data) == "\xc2\xb7loop");
    CHECK(std::string(a.t.expects[3].kind) == "nolog");

    // refused: F without its @file, a kind without its string, text behind
    // the string, an unterminated string, @file without a name, @command
    // without a command
    CHECK(Test("; @source F x.bas\n; @nofiles\n").rc == -1);
    CHECK(Test("; @source none\n; @expect stdout rc=0\n").rc == -1);
    CHECK(Test("; @source none\n; @expect stdout \"rc=0\" x\n").rc == -1);
    CHECK(Test("; @source none\n; @expect screen d \"abc\n").rc == -1);
    CHECK(Test("; @source none\n; @nofiles\n; @file \"abc\"\n").rc == -1);
    CHECK(Test("; @source none\n; @nofiles\n; @command\n").rc == -1);
}

TEST_CASE("bug-orig: @command in the session script", "[bugorig]")
{
    Test a("; @file bo.bas \"a\\n\"\n; @source F bo.bas\n; @command blitz2:ted @FILE@\n"
           "; @nofiles\n", "ted-x");
    REQUIRE(a.rc == 0);
    tedab_run runs[1] = { { &a.t, TEDAB_R5 } };
    char *s = tedab_session_script(runs, 1, 40000, 1);

    REQUIRE(s != nullptr);
    CHECK(std::string(s).find("TEDAB:tests/ted-x.drv TEDRUN:out/ blitz2:ted TEDRUN:work/bo.bas "
                              ">TEDRUN:out/stdout\n") != std::string::npos);
    free(s);
}

TEST_CASE("bug-orig expectations", "[bugorig]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string d(dir);
    mkdir((d + "/work").c_str(), 0755);
    mkdir((d + "/out").c_str(), 0755);
    auto put = [&](const std::string &name, const std::string &data) {
        FILE *f = fopen((d + "/" + name).c_str(), "wb");
        fwrite(data.data(), 1, data.size(), f);
        fclose(f);
    };
    put("work/blk.txt", std::string("a\0b", 3));
    put("out/stdout", "inject: rc=0\nrc=0\n");
    put("out/log", "step 1\n");
    put("out/joined.txt", "  0 |a=1.loop  \xc2\xb7\xc2\xb7loop\n");
    tedab_sources src = { "R5", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0 };
    auto check = [&](const char *script, std::string *rep = nullptr) {
        Test t(script);
        REQUIRE(t.rc == 0);
        text out = {};
        int n = tedab_check_expects(&t.t, dir, &src, &out);
        if (rep)
            *rep = out.p ? out.p : "";
        free(out.p);
        return n;
    };
    std::string rep;

    CHECK(check("; @source none\n; @expect data blk.txt \"a\\x00b\"\n") == 0);
    CHECK(check("; @source none\n; @expect data blk.txt \"a\\x00c\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: blk.txt differs from the expected contents (data)\n");
    CHECK(check("; @source none\n; @expect data nosuch \"a\"\n") == 1);
    CHECK(check("; @source none\n; @expect stdout \"inject: rc=0\"\n") == 0);
    CHECK(check("; @source none\n; @expect nostdout \"inject: rc=0\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: stdout has \"inject: rc=0\"\n");
    // the text in the report as in the directive
    CHECK(check("; @source none\n; @expect nostdout \"rc=0\\n\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: stdout has \"rc=0\\n\"\n");
    CHECK(check("; @source none\n; @expect log \"step 1\"\n; @expect nolog \"step 2\"\n") == 0);
    CHECK(check("; @source none\n; @expect screen joined \"a=1.loop\"\n") == 0);
    CHECK(check("; @source none\n; @expect noscreen joined \"\\xc2\\xb7loop\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: screen joined has \"\xc2\xb7loop\"\n");
    CHECK(check("; @source none\n; @expect screen nosuch \"x\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: dump nosuch.txt missing\n");
    CHECK(check("; @source none\n; @expect file blk.txt \"a\"\n") == 0);
    // a text with a NUL: the bytes of the file, not a C string
    CHECK(check("; @source none\n; @expect file blk.txt \"a\\x00b\"\n") == 0);
    CHECK(check("; @source none\n; @expect file blk.txt \"\\x00b\"\n") == 0);
    CHECK(check("; @source none\n; @expect file blk.txt \"a\\x00c\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: file blk.txt lacks \"a\\x00c\"\n");
    CHECK(check("; @source none\n; @expect nofile blk.txt \"b\\x00\"\n") == 0);
    CHECK(check("; @source none\n; @expect nofile blk.txt \"a\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: file blk.txt has \"a\"\n");
    CHECK(check("; @source none\n; @expect file nosuch \"a\"\n", &rep) == 1);
    CHECK(rep == "  R5 expect: nosuch missing\n");
    // a missing file has no text in it
    CHECK(check("; @source none\n; @expect noscreen nosuch \"x\"\n") == 0);
    for (const char *f : { "work/blk.txt", "out/stdout", "out/log", "out/joined.txt" })
        remove((d + "/" + f).c_str());
    rmdir((d + "/work").c_str());
    rmdir((d + "/out").c_str());
    rmdir(dir);
}

TEST_CASE("expectation corpus: the prev combinations use the prev corpus output", "[test]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string d(dir);
    for (const char *s : { "/work", "/out", "/cur", "/prev" })
        mkdir((d + s).c_str(), 0755);
    auto put = [&](const std::string &name, const std::string &data) {
        FILE *f = fopen((d + "/" + name).c_str(), "wb");
        fwrite(data.data(), 1, data.size(), f);
        fclose(f);
    };
    // the corpus' executable of this build and of the prev build differ
    // (an intended change of a library); each combination built its own
    put("cur/t", "current");
    put("prev/t", "previous");
    put("work/t", "current");
    Test t("; @source none\n; @expect corpus t t\n");
    REQUIRE(t.rc == 0);
    auto check = [&](const char *combo, bool with_prev, std::string *rep = nullptr) {
        std::string cur = d + "/cur", prev = d + "/prev";
        tedab_sources src = { combo, nullptr, nullptr, cur.c_str(), nullptr, nullptr,
                              with_prev ? prev.c_str() : nullptr, 0 };
        text out = {};
        int n = tedab_check_expects(&t.t, dir, &src, &out);
        if (rep)
            *rep = out.p ? out.p : "";
        free(out.p);
        return n;
    };
    std::string rep;

    // the combinations of this build: the current corpus output
    CHECK(check("Cc", true) == 0);
    CHECK(check("Cc", false) == 0);
    // Pc with the previous commit's executable: the prev output, though it
    // differs from the current one
    put("work/t", "previous");
    CHECK(check("Pc", true) == 0);
    // broken on purpose: a prev executable that is not the prev corpus
    // output, a current executable that is the prev one
    put("work/t", "something else");
    CHECK(check("Pc", true, &rep) == 1);
    CHECK(rep == "  Pc expect: t differs from the expected contents (corpus)\n");
    CHECK(check("Cc", true) == 1);
    // without corpus_out_prev the current output is the reference
    put("work/t", "previous");
    CHECK(check("Pc", false) == 1);
    put("work/t", "current");
    CHECK(check("Pc", false) == 0);
    for (const char *f : { "work/t", "cur/t", "prev/t" })
        remove((d + "/" + f).c_str());
    for (const char *s : { "/work", "/out", "/cur", "/prev" })
        rmdir((d + s).c_str());
    rmdir(dir);
}

// the pass that compares with the original (exe_info): the executable of the
// port's compiler is information, every other file and the original's
// compiler stay strict (OpenSpec change originals-compare-outputs)
TEST_CASE("exe_info: an executable is information against the original", "[test]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string d(dir);
    for (const char *s : { "/work", "/out", "/orig" })
        mkdir((d + s).c_str(), 0755);
    auto put = [&](const std::string &name, const std::string &data) {
        FILE *f = fopen((d + "/" + name).c_str(), "wb");
        fwrite(data.data(), 1, data.size(), f);
        fclose(f);
    };
    put("orig/t", "the original's executable");
    put("work/t", "the port's executable");
    Test t("; @source none\n; @expect corpus t t\n");
    REQUIRE(t.rc == 0);
    auto check = [&](const char *combo, int exe_info, std::string *rep = nullptr) {
        std::string orig = d + "/orig";
        tedab_sources src = { combo, nullptr, nullptr, orig.c_str(), nullptr, nullptr, nullptr,
                              exe_info };
        text out = {};
        int n = tedab_check_expects(&t.t, dir, &src, &out);
        if (rep)
            *rep = out.p ? out.p : "";
        free(out.p);
        return n;
    };
    std::string rep;

    // the port's compiler: another executable is reported, not counted
    CHECK(check("Cc", 1, &rep) == 0);
    CHECK(rep.find("t differs from the expected contents (corpus; informational") != std::string::npos);
    // broken on purpose: without exe_info (the pass of all) it is a problem
    CHECK(check("Cc", 0) == 1);
    // the original's compiler and TED: its executable must be the corpus'
    CHECK(check("R5", 1) == 1);
    // a missing executable stays a problem
    remove((d + "/work/t").c_str());
    CHECK(check("Cc", 1) == 1);
    remove((d + "/orig/t").c_str());
    for (const char *s : { "/work", "/out", "/orig" })
        rmdir((d + s).c_str());
    rmdir(dir);
}

TEST_CASE("exe_info: the files of two runs with different compilers", "[test]")
{
    char dir[] = "/tmp/test_tedab_XXXXXX";
    REQUIRE(mkdtemp(dir) != nullptr);
    std::string d(dir);
    auto put = [&](const std::string &name, const std::string &data) {
        FILE *f = fopen((d + "/" + name).c_str(), "wb");
        fwrite(data.data(), 1, data.size(), f);
        fclose(f);
    };
    for (const char *c : { "R5", "Cc" }) {
        mkdir((d + "/" + c).c_str(), 0755);
        mkdir((d + "/" + c + "/out").c_str(), 0755);
        mkdir((d + "/" + c + "/work").c_str(), 0755);
        put(std::string(c) + "/out/result", "OK\n");
        put(std::string(c) + "/out/stdout", "rc=0\n");
        put(std::string(c) + "/out/log", "step 1\n");
        put(std::string(c) + "/work/a.bb2", "same\n");
    }
    put("R5/work/t", "the original's executable");
    put("Cc/work/t", "the port's executable");
    Test t("; @source none\n; @expect corpus t t\n");
    REQUIRE(t.rc == 0);
    auto compare = [&](const tedab_test *info, std::string *rep) {
        text out = {};
        int v = tedab_compare_runs((d + "/R5").c_str(), (d + "/Cc").c_str(), "R5", "Cc", nullptr,
                                   8, info, &out);
        if (rep)
            *rep = out.p ? out.p : "";
        free(out.p);
        return v;
    };
    std::string rep;

    CHECK(tedab_pair_mixed(tedab_pair("R5-Cc")));
    CHECK(!tedab_pair_mixed(tedab_pair("Cc-Pc")));
    // the executable differs: information only
    CHECK(compare(&t.t, &rep) == 0);
    CHECK(rep.find("file work.t differs (informational") != std::string::npos);
    // broken on purpose: strict without exe_info
    CHECK(compare(nullptr, &rep) == 1);
    CHECK(rep.find("file work.t differs\n") != std::string::npos);
    // another file that differs still counts, also with exe_info
    put("Cc/work/a.bb2", "other\n");
    CHECK(compare(&t.t, &rep) == 1);
    CHECK(rep.find("file work.a.bb2 differs\n") != std::string::npos);
    for (const char *c : { "R5", "Cc" }) {
        for (const char *f : { "/out/result", "/out/stdout", "/out/log", "/work/a.bb2", "/work/t" })
            remove((d + "/" + c + f).c_str());
        rmdir((d + "/" + c + "/out").c_str());
        rmdir((d + "/" + c + "/work").c_str());
        rmdir((d + "/" + c).c_str());
    }
    rmdir(dir);
}

TEST_CASE("bug-orig verdict", "[bugorig]")
{
    const char *bad = "  - expect: blk.txt differs from the expected contents (data)\n";

    // the reference shows the correct behaviour: the test is broken
    CHECK(tedab_bugorig_verdict("OK", "", "OK", bad, 0) == TEDAB_BROKEN);
    CHECK(tedab_bugorig_verdict("OK", "", "OK", "", 0) == TEDAB_BROKEN);
    // the port is correct
    CHECK(tedab_bugorig_verdict("OK", bad, "OK", "", 1) == TEDAB_FIXED);
    CHECK(tedab_bugorig_verdict("TIMEOUT", "", "OK", "", -1) == TEDAB_FIXED);
    // the port shows what the original shows
    CHECK(tedab_bugorig_verdict("OK", bad, "OK", bad, 0) == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict("TIMEOUT", "", "TIMEOUT", "", -1) == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict("FAIL step 3 timeout", bad, "FAIL step 3 timeout", bad, -1)
          == TEDAB_REPRODUCED);
    // neither
    CHECK(tedab_bugorig_verdict("OK", bad, "OK", bad, 1) == TEDAB_DIFFERS);
    CHECK(tedab_bugorig_verdict("TIMEOUT", "", "FAIL step 3 timeout", "", -1) == TEDAB_DIFFERS);
    // a crash (the crash check ended the session): a record of TIMEOUT differs, one of CRASH not
    CHECK(tedab_bugorig_verdict("TIMEOUT", "", "CRASH", "", -1) == TEDAB_DIFFERS);
    CHECK(tedab_bugorig_verdict("CRASH", "", "CRASH", "", -1) == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict("CRASH", "", "TIMEOUT", "", -1) == TEDAB_DIFFERS);
    CHECK(tedab_bugorig_verdict("OK", bad, "OK", "  - expect: x missing\n", 0) == TEDAB_DIFFERS);
    // a wildcard line of the recorded original (behind "# varies: REASON",
    // removed before the verdict): the state line and a problem line
    CHECK(tedab_bugorig_verdict("FAIL step *", bad, "FAIL step 3 timeout", bad, -1)
          == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict("FAIL step 4*", bad, "FAIL step 3 timeout", bad, -1)
          == TEDAB_DIFFERS);
    CHECK(tedab_bugorig_verdict("OK", "  - expect: blk.txt differs*\n", "OK", bad, 0)
          == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict("OK", "...\n", "OK", bad, 0) == TEDAB_REPRODUCED);
    CHECK(std::string(tedab_verdict_name(TEDAB_REPRODUCED)) == "REPRODUCED");
    CHECK(std::string(tedab_verdict_name(TEDAB_BROKEN)) == "BROKEN");
}

TEST_CASE("fixed bug-orig test: @fixed-orig #N without a pair", "[bugorig][fixed]")
{
    // tests/bug-orig/ted: the mode flag of tedab_test_parse_mode (bugorig 1)
    const char *head = "; @source none\n; @nofiles\n";
    auto parse = [&](const char *directive, int bugorig, unsigned *bug = nullptr) {
        std::string s = std::string(head) + directive + "\n";
        tedab_test t;
        char err[300] = "";
        int rc = tedab_test_parse_mode("x", s.c_str(), &t, err, sizeof err, bugorig);

        if (bug)
            *bug = t.fixed_bug;
        tedab_test_free(&t);
        return rc ? std::string(err) : std::string();
    };
    unsigned bug = 0;

    CHECK(parse("; @fixed-orig #123", 1, &bug).empty());
    CHECK(bug == 123u);
    CHECK(parse("; @other", 1, &bug).empty());      // an open bug: no @fixed-orig
    CHECK(bug == 0u);
    // the mode 0 form is the one of the A/B scripts: a pair is needed
    CHECK(parse("; @fixed-orig #123", 0).find("@fixed-orig #NNN PAIR") != std::string::npos);
    CHECK(parse("; @fixed-orig #123 R5-Cc", 0).empty());
    // broken on purpose: a pair, twice, no #, no issue, leading zero
    CHECK(parse("; @fixed-orig #123 R5-Cc", 1).find("no pair") != std::string::npos);
    CHECK(parse("; @fixed-orig #1\n; @fixed-orig #2", 1).find("@fixed-orig twice") != std::string::npos);
    CHECK(parse("; @fixed-orig 123", 1).find("@fixed-orig #NNN (no pair") != std::string::npos);
    CHECK(parse("; @fixed-orig", 1).find("@fixed-orig #NNN (no pair") != std::string::npos);
    CHECK(parse("; @fixed-orig #012", 1).find("@fixed-orig #NNN (no pair") != std::string::npos);
    CHECK(parse("; @fixed-orig #0", 1).find("@fixed-orig #NNN (no pair") != std::string::npos);
    // no combination after the number: the form "#N Cc" is refused too
    CHECK(parse("; @fixed-orig #123 Cc", 1).find("no pair, no combination") != std::string::npos);
    CHECK(parse("; @fixed-orig #123 C5", 1).find("no pair, no combination") != std::string::npos);
    CHECK(parse("; @fixed-orig #123 Cc Cc", 1).find("no pair, no combination") != std::string::npos);
    CHECK(parse("; @fixed-orig #123 Cc-Pc", 1).find("no pair, no combination") != std::string::npos);
    CHECK(parse("; @fixed-orig #123 Cc", 0).find("Cc is no compared pair") != std::string::npos);
    // the old name of the directive: refused with the new one
    CHECK(parse("; @fixed #123", 1).find("@fixed is now @fixed-orig (@fixed-orig #NNN)") != std::string::npos);
    CHECK(parse("; @fixed #123 Cc", 1).find("@fixed is now @fixed-orig") != std::string::npos);

    // the verdict from the expectations alone: no recorded original
    const char *bad = "  - expect: blk.txt differs from the expected contents (data)\n";

    CHECK(tedab_fixed_verdict("OK", "") == TEDAB_FIXED);
    CHECK(tedab_fixed_verdict("OK", bad) == TEDAB_REGRESSED);    // the bug shows again
    CHECK(tedab_fixed_verdict("TIMEOUT", "") == TEDAB_REGRESSED);
    CHECK(tedab_fixed_verdict("FAIL step 3 timeout", bad) == TEDAB_REGRESSED);
    CHECK(tedab_fixed_verdict("OK", "x") != TEDAB_FIXED);        // broken on purpose
    CHECK(std::string(tedab_verdict_name(TEDAB_REGRESSED)) == "REGRESSED");
    CHECK(std::string(tedab_verdict_name(TEDAB_FIXED)) == "FIXED");
}

TEST_CASE("recorded original", "[bugorig]")
{
    // the R5 observation as a file (NAME.orig) and back; the verdicts
    // against the file's state and problems need no reference run
    const char *bad = "  - expect: stdout has \"x\"\n  - expect: blk.txt missing\n";
    struct text t;
    char err[200], *state, *problems;

    REQUIRE(tedab_orig_format("OK", bad, "TED 1.1 under blitz2 2.10 (R5)", &t, err, sizeof err) == 0);
    CHECK(std::string(t.p) == std::string("# TED 1.1 under blitz2 2.10 (R5)\n[state]\nOK\n[problems]\n") + bad);
    REQUIRE(tedab_orig_parse(t.p, &state, &problems, err, sizeof err) == 0);
    CHECK(std::string(state) == "OK");
    CHECK(std::string(problems) == bad);
    CHECK(tedab_bugorig_verdict(state, problems, "OK", bad, 0) == TEDAB_REPRODUCED);
    CHECK(tedab_bugorig_verdict(state, problems, "OK", "", 0) == TEDAB_FIXED);
    CHECK(tedab_bugorig_verdict(state, problems, "TIMEOUT", "", -1) == TEDAB_DIFFERS);
    free(state);
    free(problems);
    free(t.p);

    // no problems, a state that is not OK, no note
    REQUIRE(tedab_orig_format("TIMEOUT (FAIL step 3 timeout)", "", nullptr, &t, err, sizeof err) == 0);
    CHECK(std::string(t.p) == "[state]\nTIMEOUT (FAIL step 3 timeout)\n[problems]\n");
    REQUIRE(tedab_orig_parse(t.p, &state, &problems, err, sizeof err) == 0);
    CHECK(std::string(state) == "TIMEOUT (FAIL step 3 timeout)");
    CHECK(std::string(problems).empty());
    free(state);
    free(problems);
    free(t.p);

    // the original shows the correct behaviour: the file says OK without problems
    REQUIRE(tedab_orig_format("OK", "", nullptr, &t, err, sizeof err) == 0);
    REQUIRE(tedab_orig_parse(t.p, &state, &problems, err, sizeof err) == 0);
    CHECK(tedab_bugorig_verdict(state, problems, "OK", bad, 0) == TEDAB_BROKEN);
    free(state);
    free(problems);
    free(t.p);

    // broken on purpose: no state, a state with a line feed, a note with
    // one, files that are not the format
    CHECK(tedab_orig_format("", "", nullptr, &t, err, sizeof err) == -1);
    CHECK(tedab_orig_format("OK\nFAIL", "", nullptr, &t, err, sizeof err) == -1);
    CHECK(tedab_orig_format("OK", "", "a\nb", &t, err, sizeof err) == -1);
    CHECK(tedab_orig_parse("", &state, &problems, err, sizeof err) == -1);
    CHECK(tedab_orig_parse("[problems]\n", &state, &problems, err, sizeof err) == -1);
    CHECK(tedab_orig_parse("[state]\nOK\n", &state, &problems, err, sizeof err) == -1);
    CHECK(tedab_orig_parse("[state]\n\n[problems]\n", &state, &problems, err, sizeof err) == -1);
    CHECK(tedab_orig_parse("# only a note\n", &state, &problems, err, sizeof err) == -1);
}

TEST_CASE("session script without the gates", "[script]")
{
    // the gates checked once for the whole run (gates_from=): no gate D (no
    // teddrive against teddrivetest, no GATE0/GATED line), the runs follow the
    // guard directly, the script stays balanced; tedprobe still runs once,
    // unchecked (no If WARN): the tests' memory layout depends on it (#340)
    Test a("; @source T t01_int\n; @roundtrip\n", "01a-rt-t01");
    tedab_run runs[2] = { { &a.t, TEDAB_R5 }, { &a.t, TEDAB_CC } };
    char *with = tedab_session_script(runs, 2, 40000, 1);
    char *without = tedab_session_script(runs, 2, 40000, 0);

    REQUIRE(with != nullptr);
    REQUIRE(without != nullptr);
    std::string sc(without), full(with);
    CHECK(sc.find("tedprobe") != std::string::npos);
    CHECK(sc.find("If WARN") == std::string::npos);
    CHECK(sc.find("GATE0") == std::string::npos);
    CHECK(sc.find("teddrivetest") == std::string::npos);
    CHECK(sc.find("GATES checked before") != std::string::npos);
    CHECK(sc.find("TEDAB:runs/01a-rt-t01/R5/out/ok") != std::string::npos);
    CHECK(sc.find("skipped (01a-rt-t01 R5 not OK)") != std::string::npos);
    // the broken input of this check: the script with the gates has them
    CHECK(full.find("If WARN") != std::string::npos);
    CHECK(full.find("teddrivetest") != std::string::npos);
    CHECK(full.find("GATED OK") != std::string::npos);
    CHECK(full.find("GATES checked before") == std::string::npos);

    char *buf = nullptr;
    size_t len = 0;
    FILE *m = open_memstream(&buf, &len);
    CHECK(tedab_check_script(without, m) == 0);
    fclose(m);
    free(buf);
    free(with);
    free(without);
}

TEST_CASE("the crash check's directives", "[test]")
{
    // only in a bug-orig script (a session per run): @crash-check off, @end-on-alert any
    {
        tedab_test t{};
        char err[300] = "";

        REQUIRE(tedab_test_parse_mode("x", "; @source none\n; @nofiles\n; @crash-check off\n; @end-on-alert any\n",
                                      &t, err, sizeof err, 1) == 0);
        CHECK(t.crash_off == 1);
        CHECK(t.end_on_alert == 1);
        tedab_test_free(&t);
    }
    {
        tedab_test t{};
        char err[300] = "";

        REQUIRE(tedab_test_parse_mode("x", "; @source none\n; @nofiles\n", &t, err, sizeof err, 1) == 0);
        CHECK((t.crash_off == 0 && t.end_on_alert == 0));
        tedab_test_free(&t);
    }
    for (const char *bad : { "; @crash-check on\n", "; @crash-check\n", "; @end-on-alert some\n",
                             "; @end-on-alert any more\n" }) {
        tedab_test t{};
        char err[300] = "";
        std::string text = std::string("; @source none\n; @nofiles\n") + bad;

        INFO(bad);
        CHECK(tedab_test_parse_mode("x", text.c_str(), &t, err, sizeof err, 1) == -1);
        CHECK((strstr(err, "@crash-check off") || strstr(err, "@end-on-alert any")));
        tedab_test_free(&t);
    }
    // not in a script of the A/B tests (sessions of several runs)
    Test a("; @source none\n; @nofiles\n; @crash-check off\n");
    CHECK(a.rc == -1);
    CHECK(strstr(a.err, "@crash-check only in a bug-orig script"));
}
