// test_cmdline - the command line of blitz2-compiler (cmdline_parse,
// shared/cmdline): the scenarios of the spec compiler/command-line-compiler -
// valid compiles (short and long names, -r), missing arguments, unknown
// options (-mode too) and AmiBlitz3's unsupported ones, the usage, no
// options, and the return code at the end of a compile.
#include <cstring>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "cmdline.h"
}

namespace {

struct parsed {
    int result;
    cmdline_job job;
    std::string msg;
};

parsed parse(std::vector<std::string> args)
{
    std::vector<char *> argv;
    static std::vector<std::string> keep;
    parsed p{};
    char msg[CMDLINE_PATHLEN + 64];   // as blitz2-compiler (compargs.c)

    keep = std::move(args);
    keep.insert(keep.begin(), "blitz2-compiler");
    for (auto &a : keep)
        argv.push_back(a.data());
    argv.push_back(nullptr);
    std::memset(msg, 'x', sizeof msg);
    p.result = cmdline_parse(int(keep.size()), argv.data(), &p.job, msg, sizeof msg);
    p.msg = msg;
    return p;
}

} // namespace

TEST_CASE("compile: -s and -e", "[cmdline]")
{
    auto p = parse({ "-s", "prog.bb2", "-e", "RAM:prog" });
    CHECK(p.result == CMDLINE_COMPILE);
    CHECK(std::string(p.job.source) == "prog.bb2");
    CHECK(std::string(p.job.exe) == "RAM:prog");
    CHECK(p.job.release_exe == 0);
    CHECK(p.job.started == 0);
    CHECK(p.job.result == CMDLINE_RC_FAIL);
    CHECK(p.msg.empty());
}

TEST_CASE("compile: long option names, any case", "[cmdline]")
{
    auto a = parse({ "-source", "prog.bb2", "-exe", "RAM:prog" });
    auto b = parse({ "-SOURCE", "prog.bb2", "-Exe", "RAM:prog" });
    for (auto *p : { &a, &b }) {
        CHECK(p->result == CMDLINE_COMPILE);
        CHECK(std::string(p->job.source) == "prog.bb2");
        CHECK(std::string(p->job.exe) == "RAM:prog");
    }
}

TEST_CASE("compile: -r / -release", "[cmdline]")
{
    for (const char *r : { "-r", "-release", "-R" }) {
        auto p = parse({ "-s", "a.bb2", r, "-e", "RAM:a" });
        CHECK(p.result == CMDLINE_COMPILE);
        CHECK(p.job.release_exe == 1);
    }
}

TEST_CASE("compile: the last value counts", "[cmdline]")
{
    auto p = parse({ "-s", "a", "-e", "x", "-s", "b", "-e", "y" });
    CHECK(p.result == CMDLINE_COMPILE);
    CHECK(std::string(p.job.source) == "b");
    CHECK(std::string(p.job.exe) == "y");
}

TEST_CASE("missing arguments", "[cmdline]")
{
    auto noexe = parse({ "-s", "prog.bb2" });
    CHECK(noexe.result == CMDLINE_FAIL);
    CHECK(noexe.msg == "no executable given (-e)");
    auto nosrc = parse({ "-e", "RAM:prog" });
    CHECK(nosrc.result == CMDLINE_FAIL);
    CHECK(nosrc.msg == "no source given (-s)");
    auto noval = parse({ "-e", "RAM:prog", "-s" });
    CHECK(noval.result == CMDLINE_FAIL);
    CHECK(noval.msg == "option -s needs an argument");
    auto empty = parse({ "-s", "", "-e", "RAM:prog" });
    CHECK(empty.result == CMDLINE_FAIL);
    CHECK(empty.msg == "option -s needs an argument");
}

TEST_CASE("a file name that does not fit", "[cmdline]")
{
    std::string ok(CMDLINE_PATHLEN - 1, 'a'), longer(CMDLINE_PATHLEN, 'a');
    CHECK(parse({ "-s", ok, "-e", "x" }).result == CMDLINE_COMPILE);
    auto p = parse({ "-s", longer, "-e", "x" });
    CHECK(p.result == CMDLINE_FAIL);
    CHECK(p.msg.rfind("file name too long: aaa", 0) == 0);
}

TEST_CASE("unknown options and stray arguments", "[cmdline]")
{
    auto p = parse({ "-s", "a", "-e", "b", "-frobnicate" });
    CHECK(p.result == CMDLINE_FAIL);
    CHECK(p.msg == "unknown option -frobnicate");
    auto q = parse({ "-s", "a", "-e", "b", "c" });
    CHECK(q.result == CMDLINE_FAIL);
    CHECK(q.msg == "unexpected argument \"c\"");
}

TEST_CASE("AmiBlitz3's other options are refused", "[cmdline]")
{
    for (const char *o : { "-d", "-debug", "-run", "-dump", "-setcom", "-setdbg", "-strbufsize",
                           "-stacksize", "-maxerrors", "-1", "-1pass", "-dform", "-PED", "-ped",
                           "-save", "-v", "-verbose" }) {
        auto p = parse({ "-s", "prog.bb2", "-e", "RAM:prog", o });
        CHECK(p.result == CMDLINE_UNSUPPORTED);
        CHECK(p.msg == std::string("option ") + o + " is not supported by blitz2-compiler");
    }
    // the first problem decides: nothing behind it is looked at
    auto p = parse({ "-d", "-s" });
    CHECK(p.result == CMDLINE_UNSUPPORTED);
}

TEST_CASE("usage", "[cmdline]")
{
    for (const char *h : { "-h", "-help", "-HELP" }) {
        auto p = parse({ h });
        CHECK(p.result == CMDLINE_HELP);
    }
    CHECK(parse({ "-s", "a", "-h", "-frobnicate" }).result == CMDLINE_HELP);
    CHECK(parse({ "-frobnicate", "-h" }).result == CMDLINE_FAIL);
}

TEST_CASE("no option: the editor", "[cmdline]")
{
    auto none = parse({});
    CHECK(none.result == CMDLINE_EDITOR);
    auto project = parse({ "work:prog.bb2" });
    CHECK(project.result == CMDLINE_EDITOR);
    CHECK(project.msg.empty());
}

TEST_CASE("the message is cut to its buffer", "[cmdline]")
{
    char *argv[] = { (char *)"blitz2-compiler", (char *)"-frobnicate", nullptr };
    char msg[8];
    cmdline_job job;
    CHECK(cmdline_parse(2, argv, &job, msg, sizeof msg) == CMDLINE_FAIL);
    CHECK(std::string(msg) == "unknown");
}

namespace {

// the set a list makes of the source's setting s: (s & keep) | add
uint32_t applied(uint32_t s, uint32_t keep, uint32_t add)
{
    return (s & keep) | add;
}

parsed compile_with(std::vector<std::string> opts)
{
    std::vector<std::string> args = { "-s", "a", "-e", "b" };
    args.insert(args.end(), opts.begin(), opts.end());
    return parse(args);
}

} // namespace

TEST_CASE("warnings: the names", "[cmdline]")
{
    // resclash, then the type warnings (spec compiler/warnings, the delta
    // of the change type-system-rework)
    const char *names[] = { "resclash", "divfrac", "divquick", "floattop",
                            "shiftfrac", "shiftwrap", "longwrap", "datafrac", "quickwrap", "constfrac",
                            "decwrap", "decpattern", "forenter", "popforstay", "forleave",
                            "clrerrscope", "seterrreturn" };
    CHECK(CMDLINE_W_COUNT == 17);
    for (int k = 0; k < 17; k++)
        CHECK(std::string(cmdline_warnings[k]) == names[k]);
    CHECK(cmdline_warnings[CMDLINE_W_RESCLASH] == std::string("resclash"));
    CHECK(cmdline_warnings[CMDLINE_W_DATAFRAC] == std::string("datafrac"));
    CHECK(cmdline_warnings[CMDLINE_W_QUICKWRAP] == std::string("quickwrap"));
    CHECK(cmdline_warnings[CMDLINE_W_CONSTFRAC] == std::string("constfrac"));
    CHECK(cmdline_warnings[CMDLINE_W_DECWRAP] == std::string("decwrap"));
    CHECK(cmdline_warnings[CMDLINE_W_DECPATTERN] == std::string("decpattern"));
    CHECK(cmdline_warnings[CMDLINE_W_FORLEAVE] == std::string("forleave"));
    CHECK(cmdline_warnings[CMDLINE_W_SETERRRETURN] == std::string("seterrreturn"));
    CHECK(cmdline_warnings[CMDLINE_W_COUNT] == nullptr);
    CHECK(CMDLINE_W_ALL == 0x1ffffu);
}

TEST_CASE("warnings: without -w and -werr the source's setting", "[cmdline]")
{
    auto p = compile_with({});
    CHECK(p.result == CMDLINE_COMPILE);
    CHECK(p.job.warn_keep == CMDLINE_W_ALL);
    CHECK(p.job.warn_add == 0u);
    CHECK(p.job.werr_keep == CMDLINE_W_ALL);
    CHECK(p.job.werr_add == 0u);
    CHECK(p.job.warnerrs == 0);
    CHECK(p.job.warnings == 0);
    for (uint32_t s : { 0u, CMDLINE_W_ALL }) {
        CHECK(applied(s, p.job.warn_keep, p.job.warn_add) == s);
        CHECK(applied(s, p.job.werr_keep, p.job.werr_add) == s);
    }
}

TEST_CASE("warnings: the items of a list", "[cmdline]")
{
    const uint32_t R = 1u << CMDLINE_W_RESCLASH;
    struct {
        const char *list;
        uint32_t from_none, from_all;   // the set from the setting 0 / all
    } cases[] = {
        { "all", CMDLINE_W_ALL, CMDLINE_W_ALL },
        { "none", 0, 0 },
        { "resclash", R, CMDLINE_W_ALL },
        { "-resclash", 0, CMDLINE_W_ALL & ~R },
        { "all,-resclash", CMDLINE_W_ALL & ~R, CMDLINE_W_ALL & ~R },
        { "none,resclash", R, R },
        { "-resclash,resclash", R, CMDLINE_W_ALL },
        { "resclash,none", 0, 0 },
        { "ALL,-ResClash", CMDLINE_W_ALL & ~R, CMDLINE_W_ALL & ~R },
    };
    for (auto &c : cases) {
        for (const char *o : { "-w", "-W", "-werr", "-WERR" }) {
            auto p = compile_with({ o, c.list });
            CAPTURE(o, c.list);
            REQUIRE(p.result == CMDLINE_COMPILE);
            bool w = o[2] == 0;
            uint32_t keep = w ? p.job.warn_keep : p.job.werr_keep;
            uint32_t add = w ? p.job.warn_add : p.job.werr_add;
            CHECK(applied(0, keep, add) == c.from_none);
            CHECK(applied(CMDLINE_W_ALL, keep, add) == c.from_all);
            // the other list is untouched
            CHECK((w ? p.job.werr_keep : p.job.warn_keep) == CMDLINE_W_ALL);
            CHECK((w ? p.job.werr_add : p.job.warn_add) == 0u);
        }
    }
}

TEST_CASE("warnings: several options are applied in order", "[cmdline]")
{
    auto p = compile_with({ "-w", "none", "-w", "resclash", "-werr", "resclash", "-werr", "-resclash" });
    CHECK(p.result == CMDLINE_COMPILE);
    CHECK(applied(0, p.job.warn_keep, p.job.warn_add) == (1u << CMDLINE_W_RESCLASH));
    CHECK(applied(CMDLINE_W_ALL, p.job.werr_keep, p.job.werr_add) == (CMDLINE_W_ALL & ~(1u << CMDLINE_W_RESCLASH)));
    // in any position, also before -s
    auto q = parse({ "-werr", "resclash", "-s", "a", "-e", "b" });
    CHECK(q.result == CMDLINE_COMPILE);
    CHECK(applied(0, q.job.werr_keep, q.job.werr_add) == (1u << CMDLINE_W_RESCLASH));
}

TEST_CASE("warnings: broken lists", "[cmdline]")
{
    struct {
        std::vector<std::string> opts;
        const char *msg;
    } cases[] = {
        { { "-w", "nosuch" }, "unknown warning \"nosuch\" in -w (known: all, none, resclash, divfrac, divquick, floattop, shiftfrac, shiftwrap, longwrap, datafrac, quickwrap, constfrac, decwrap, decpattern, forenter, popforstay, forleave, clrerrscope, seterrreturn)" },
        { { "-werr", "all,resclashx" },
          "unknown warning \"resclashx\" in -werr (known: all, none, resclash, divfrac, divquick, floattop, shiftfrac, shiftwrap, longwrap, datafrac, quickwrap, constfrac, decwrap, decpattern, forenter, popforstay, forleave, clrerrscope, seterrreturn)" },
        { { "-w", "-all" }, "unknown warning \"-all\" in -w (known: all, none, resclash, divfrac, divquick, floattop, shiftfrac, shiftwrap, longwrap, datafrac, quickwrap, constfrac, decwrap, decpattern, forenter, popforstay, forleave, clrerrscope, seterrreturn)" },
        { { "-w", "res" }, "unknown warning \"res\" in -w (known: all, none, resclash, divfrac, divquick, floattop, shiftfrac, shiftwrap, longwrap, datafrac, quickwrap, constfrac, decwrap, decpattern, forenter, popforstay, forleave, clrerrscope, seterrreturn)" },
        { { "-w", "all,,resclash" }, "empty item in -w \"all,,resclash\"" },
        { { "-w", "resclash," }, "empty item in -w \"resclash,\"" },
        { { "-werr", "," }, "empty item in -werr \",\"" },
        { { "-w", "-" }, "empty item in -w \"-\"" },
        { { "-w", "" }, "option -w needs an argument" },
        { { "-werr" }, "option -werr needs an argument" },
    };
    for (auto &c : cases) {
        auto p = compile_with(c.opts);
        CAPTURE(c.msg);
        CHECK(p.result == CMDLINE_FAIL);
        CHECK(p.msg == c.msg);
    }
    // -wx is not -w
    auto p = compile_with({ "-wx", "all" });
    CHECK(p.result == CMDLINE_FAIL);
    CHECK(p.msg == "unknown option -wx");
}

TEST_CASE("warnings: the usage lists the options and the names", "[cmdline]")
{
    std::string u = cmdline_usage;
    for (const char *o : { "-w LIST", "-werr LIST", "all, none, NAME, -NAME" })
        CHECK(u.find(o) != std::string::npos);
    for (int k = 0; cmdline_warnings[k]; k++)
        CHECK(u.find(cmdline_warnings[k]) != std::string::npos);
}

TEST_CASE("return code: the end of a compile (cmdline_rc)", "[cmdline]")
{
    auto p = compile_with({});
    REQUIRE(p.result == CMDLINE_COMPILE);
    cmdline_job &j = p.job;
    CHECK(CMDLINE_RC_WARN == 5);
    // no warnings: 0; written after warnings: 5 (RETURN_WARN)
    CHECK(cmdline_rc(&j, 0, 0, 1) == CMDLINE_RC_OK);
    j.warnings = 1;
    CHECK(cmdline_rc(&j, 0, 0, 1) == CMDLINE_RC_WARN);
    j.warnings = 255;
    CHECK(cmdline_rc(&j, 0, 0, 1) == CMDLINE_RC_WARN);
    // a warning and a compile error: 10; nothing written: 20
    CHECK(cmdline_rc(&j, 0, 1, 0) == CMDLINE_RC_ERROR);
    CHECK(cmdline_rc(&j, 0, 0, 0) == CMDLINE_RC_FAIL);
    // set-up errors: all warnings that are errors 10, else 20 (also
    // with a printed warning)
    j.warnerrs = 1;
    CHECK(cmdline_rc(&j, 1, 0, 0) == CMDLINE_RC_ERROR);
    CHECK(cmdline_rc(&j, 2, 0, 0) == CMDLINE_RC_FAIL);
    j.warnings = 0;
    j.warnerrs = 0;
    CHECK(cmdline_rc(&j, 1, 0, 0) == CMDLINE_RC_FAIL);
    CHECK(cmdline_rc(&j, 0, 1, 1) == CMDLINE_RC_ERROR);
}

TEST_CASE("blitz2-compiler: -mode is an unknown option", "[cmdline]")
{
    // with or without a value
    for (auto args : { std::vector<std::string>{ "-s", "prog.bb2", "-e", "RAM:prog", "-mode", "ab3" },
                       std::vector<std::string>{ "-mode" } }) {
        auto m = parse(args);
        CHECK(m.result == CMDLINE_FAIL);
        CHECK(m.msg == "unknown option -mode");
    }
}

TEST_CASE("blitz2-compiler: the usage", "[cmdline]")
{
    std::string u = cmdline_usage;
    CHECK(u.rfind("usage: blitz2-compiler ", 0) == 0);
    for (const char *o : { "-s, -source", "-e, -exe", "-r, -release", "-w LIST", "-werr LIST", "-h, -help" })
        CHECK(u.find(o) != std::string::npos);
    CHECK(u.find("-mode") == std::string::npos);
    for (int k = 0; cmdline_warnings[k]; k++)
        CHECK(u.find(cmdline_warnings[k]) != std::string::npos);
}
