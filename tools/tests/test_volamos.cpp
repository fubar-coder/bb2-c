// test_volamos - lib/volamos against a fake volamos (fake_volamos.c, built
// as `volamos` in FAKE_VOLAMOS_DIR): finding it (not in PATH, switched off
// with BB2C_VOLAMOS=0), its version (below the minimum, at it, above it,
// unreadable: the broken inputs give no host compile and their reason), the
// port's mathffp.library (built, not built: the broken input), the
// argument lists of a plain compile, a build= part, a cli=ab3 compile and
// one with --libs-dir,
// and the ends of a call (exit 0 and 5 with rc=N appended, 97 a timeout,
// 98, a signal and a program that cannot start: failed; a call still
// running at its host limit: killed, slow), and the host slots (the limit
// from BB2C_VOLAMOS_MAX, the file max or the default; a full set refused
// without wait, the wait for a freed slot measured).
#include <sys/stat.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <chrono>
#include <thread>
#include <string>
#include <vector>
#include <snitch/snitch.hpp>
extern "C" {
#include "volamos.h"
}

#ifndef FAKE_VOLAMOS_DIR
#error FAKE_VOLAMOS_DIR: the directory of the fake volamos
#endif

static const char *const fake_vars[] = { "FAKE_VOLAMOS_VERSION", "FAKE_VOLAMOS_ARGS", "FAKE_VOLAMOS_MATCH",
                                         "FAKE_VOLAMOS_STDOUT", "FAKE_VOLAMOS_STDERR", "FAKE_VOLAMOS_TOUCH",
                                         "FAKE_VOLAMOS_SIGNAL", "FAKE_VOLAMOS_EXIT", "FAKE_VOLAMOS_SLEEP",
                                         "FAKE_VOLAMOS_COV", "FAKE_VOLAMOS_COV_MAGIC",
                                         VOLAMOS_ENV, VOLAMOS_MAX_ENV };

static void clean_env()
{
    for (const char *v : fake_vars)
        unsetenv(v);
}

static std::string read_text(const std::string &path)
{
    std::string s;
    FILE *f = fopen(path.c_str(), "rb");
    int c;

    if (!f)
        return "(missing)";
    while ((c = fgetc(f)) != EOF)
        s += (char)c;
    fclose(f);
    return s;
}

static std::string tmpdir()
{
    char t[] = "/tmp/test_volamos.XXXXXX";
    const char *d = mkdtemp(t);

    REQUIRE(d != nullptr);
    return d;
}

// a directory with a file mathffp.library (the port's library stands in: only its presence
// counts), removed at the end
static std::string fake_libs_dir;

static void fake_libs_remove()
{
    unlink((fake_libs_dir + "/" VOLAMOS_MATHFFP).c_str());
    rmdir(fake_libs_dir.c_str());
}

static const std::string &fake_libs()
{
    if (fake_libs_dir.empty()) {
        fake_libs_dir = tmpdir();
        FILE *f = fopen((fake_libs_dir + "/" VOLAMOS_MATHFFP).c_str(), "wb");
        REQUIRE(f != nullptr);
        fclose(f);
        std::atexit(fake_libs_remove);
    }
    return fake_libs_dir;
}

static std::string probe_why(const char *version, const char *path = FAKE_VOLAMOS_DIR)
{
    struct volamos_probe p;

    clean_env();
    if (version)
        setenv("FAKE_VOLAMOS_VERSION", version, 1);
    volamos_check(&p, path, fake_libs().c_str());
    clean_env();
    if (p.usable)
        return std::string("usable ") + p.version;
    CHECK(p.why[0] != 0);
    CHECK(strchr(p.why, '\n') == nullptr);
    return p.why;
}

TEST_CASE("the version is the first X.Y.Z of the first line", "[volamos]")
{
    unsigned v[3];

    REQUIRE(volamos_version_parse("volamos 0.25.0", v) == 0);
    CHECK((v[0] == 0 && v[1] == 25 && v[2] == 0));
    REQUIRE(volamos_version_parse("volamos 12.3.45 (abc 1.2.3)\nx 9.9.9", v) == 0);
    CHECK((v[0] == 12 && v[1] == 3 && v[2] == 45));
    CHECK(volamos_version_parse("volamos 0.25", v) == -1);
    CHECK(volamos_version_parse("volamos\n0.25.0", v) == -1);
    CHECK(volamos_version_parse("", v) == -1);
    CHECK(volamos_version_parse("volamos 0.999999.1", v) == -1);
}

TEST_CASE("the minimum and no upper bound", "[volamos]")
{
    const unsigned below[] = { 0, 24, 9 }, at[] = { 0, 25, 0 }, patch[] = { 0, 25, 1 }, minor[] = { 0, 26, 0 },
                   major[] = { 1, 0, 0 }, old_major[] = { 0, 0, 99 };

    CHECK(!volamos_version_ok(below));
    CHECK(!volamos_version_ok(old_major));
    CHECK(volamos_version_ok(at));
    CHECK(volamos_version_ok(patch));
    CHECK(volamos_version_ok(minor));
    CHECK(volamos_version_ok(major));
}

TEST_CASE("finding volamos and checking its version", "[volamos]")
{
    // not in PATH
    CHECK(probe_why(nullptr, "/nonexistent-dir:/nonexistent-too") == "no volamos in PATH");
    // switched off
    {
        struct volamos_probe p;

        clean_env();
        setenv(VOLAMOS_ENV, "0", 1);
        volamos_check(&p, FAKE_VOLAMOS_DIR, fake_libs().c_str());
        clean_env();
        CHECK(!p.usable);
        CHECK(std::string(p.why) == "BB2C_VOLAMOS=0");
    }
    // another value of the switch does not turn it off
    {
        struct volamos_probe p;

        clean_env();
        setenv(VOLAMOS_ENV, "1", 1);
        volamos_check(&p, FAKE_VOLAMOS_DIR, fake_libs().c_str());
        clean_env();
        CHECK(p.usable);
    }
    // below the minimum (broken input: the emulator, the reason names the version and the minimum)
    CHECK(probe_why("volamos 0.24.9") == "volamos 0.24.9 below 0.25.0");
    // at the minimum, above it (no upper bound)
    CHECK(probe_why("volamos 0.25.0") == "usable 0.25.0");
    CHECK(probe_why(nullptr) == "usable 0.25.0");
    CHECK(probe_why("volamos 0.26.3") == "usable 0.26.3");
    CHECK(probe_why("volamos 2.0.0") == "usable 2.0.0");
    // unreadable (broken input)
    CHECK(probe_why("volamos development build") == "volamos version unreadable: \"volamos development build\"");
    CHECK(probe_why("") == "volamos version unreadable: \"\"");
    // the found program is the one in PATH
    {
        struct volamos_probe p;

        clean_env();
        volamos_check(&p, "/nonexistent-dir:" FAKE_VOLAMOS_DIR, fake_libs().c_str());
        CHECK(p.usable);
        CHECK(std::string(p.path) == FAKE_VOLAMOS_DIR "/volamos");
    }
}

TEST_CASE("the port's mathffp.library", "[volamos]")
{
    struct volamos_probe p;
    std::string none = tmpdir();

    clean_env();
    // built: usable, its directory for --libs-dir
    volamos_check(&p, FAKE_VOLAMOS_DIR, fake_libs().c_str());
    CHECK(p.usable);
    CHECK(std::string(p.libs_dir) == fake_libs());
    // not built (broken input: the emulator, the reason names the directory)
    volamos_check(&p, FAKE_VOLAMOS_DIR, none.c_str());
    CHECK(!p.usable);
    CHECK(std::string(p.why) == "no mathffp.library of the port in " + none + " (tools/mathffplib)");
    // a directory of that name is no library
    REQUIRE(mkdir((none + "/" VOLAMOS_MATHFFP).c_str(), 0755) == 0);
    volamos_check(&p, FAKE_VOLAMOS_DIR, none.c_str());
    CHECK(!p.usable);
    rmdir((none + "/" VOLAMOS_MATHFFP).c_str());
    rmdir(none.c_str());
    // a host side without an m68k build
    volamos_check(&p, FAKE_VOLAMOS_DIR, "");
    CHECK(!p.usable);
    CHECK(std::string(p.why) == "no mathffp.library of the port in (no m68k build) (tools/mathffplib)");
    // the reasons before it come first
    setenv(VOLAMOS_ENV, "0", 1);
    volamos_check(&p, FAKE_VOLAMOS_DIR, "");
    clean_env();
    CHECK(std::string(p.why) == "BB2C_VOLAMOS=0");
}

static std::vector<std::string> argv_of(const struct volamos_call &c)
{
    std::vector<std::string> v;
    char **a = volamos_argv(&c);

    REQUIRE(a != nullptr);
    for (size_t i = 0; a[i]; i++)
        v.push_back(a[i]);
    volamos_argv_free(a);
    return v;
}

TEST_CASE("the argument lists", "[volamos]")
{
    struct volamos_call c = {};
    const char *const plain_assigns[] = { "blitz2:CORPUS:blitz2" };
    const char *const plain_args[] = { "CORPUS:jobs" };

    c.volamos = "/bin/volamos";
    c.sys_dir = "/w/clib/emu/volamos-sys";
    c.volume = "CORPUS";
    c.volume_dir = "/w/clib/vol";
    c.assigns = plain_assigns;
    c.nassigns = 1;
    c.stack = 40000;
    c.timeout = 120;
    c.program = "/w/clib/vol/blitz2/blitz2";
    c.args = plain_args;
    c.nargs = 1;
    // a plain compile: tedstub's job list
    CHECK(argv_of(c) == std::vector<std::string>{ "/bin/volamos", "--no-config", "--volumes-dir",
                                                  "/w/clib/emu/volamos-sys", "-V", "CORPUS:/w/clib/vol", "-a",
                                                  "blitz2:CORPUS:blitz2", "--stack", "40000", "--timeout", "120",
                                                  "/w/clib/vol/blitz2/blitz2", "CORPUS:jobs" });
    // a build= part: its compiler and job list in CORPUS:PART
    {
        const char *const a[] = { "blitz2:CORPUS:ID.test/.build-1/blitz2" };
        const char *const g[] = { "CORPUS:ID.test/.build-1/jobs" };

        c.assigns = a;
        c.args = g;
        c.program = "/w/c0/vol/ID.test/.build-1/blitz2/blitz2";
        CHECK(argv_of(c) == std::vector<std::string>{ "/bin/volamos", "--no-config", "--volumes-dir",
                                                      "/w/clib/emu/volamos-sys", "-V", "CORPUS:/w/clib/vol", "-a",
                                                      "blitz2:CORPUS:ID.test/.build-1/blitz2", "--stack",
                                                      "40000", "--timeout", "120",
                                                      "/w/c0/vol/ID.test/.build-1/blitz2/blitz2",
                                                      "CORPUS:ID.test/.build-1/jobs" });
    }
    // cli=ab3: Blitz3: too, the current directory the source's, the command line of blitz2-ab3
    {
        const char *const a[] = { "blitz2:CORPUS:blitz2", "Blitz3:CORPUS:Blitz3" };
        const char *const g[] = { "-s", "CORPUS:src/test.ab3", "-e", "CORPUS:out/test", "-r" };

        c.assigns = a;
        c.nassigns = 2;
        c.args = g;
        c.nargs = 5;
        c.cwd = "CORPUS:src";
        c.program = "/w/clib/vol/blitz2/blitz2";
        CHECK(argv_of(c) == std::vector<std::string>{
                                "/bin/volamos", "--no-config", "--volumes-dir", "/w/clib/emu/volamos-sys", "-V",
                                "CORPUS:/w/clib/vol", "-a", "blitz2:CORPUS:blitz2", "-a", "Blitz3:CORPUS:Blitz3",
                                "--cwd", "CORPUS:src", "--stack", "40000", "--timeout", "120",
                                "/w/clib/vol/blitz2/blitz2", "-s", "CORPUS:src/test.ab3", "-e", "CORPUS:out/test",
                                "-r" });
    }
    // the port's mathffp.library: --libs-dir after the volumes directory
    {
        c.libs_dir = "/b/tools/mathffplib/libs";
        c.nassigns = 1;
        c.nargs = 1;
        c.args = plain_args;
        c.assigns = plain_assigns;
        c.cwd = nullptr;
        CHECK(argv_of(c) == std::vector<std::string>{ "/bin/volamos", "--no-config", "--volumes-dir",
                                                      "/w/clib/emu/volamos-sys", "--libs-dir",
                                                      "/b/tools/mathffplib/libs", "-V", "CORPUS:/w/clib/vol", "-a",
                                                      "blitz2:CORPUS:blitz2", "--stack", "40000", "--timeout",
                                                      "120", "/w/clib/vol/blitz2/blitz2", "CORPUS:jobs" });
    }
    // a TEST: volume (coverage): after CORPUS:, which stays the default current directory
    {
        c.libs_dir = nullptr;
        c.test_dir = "/w/clib/emu/volamos-test";
        CHECK(argv_of(c) == std::vector<std::string>{ "/bin/volamos", "--no-config", "--volumes-dir",
                                                      "/w/clib/emu/volamos-sys", "-V", "CORPUS:/w/clib/vol", "-V",
                                                      "TEST:/w/clib/emu/volamos-test", "-a", "blitz2:CORPUS:blitz2",
                                                      "--stack", "40000", "--timeout", "120",
                                                      "/w/clib/vol/blitz2/blitz2", "CORPUS:jobs" });
        // with --cwd, Blitz3: and five arguments: still within the list's room
        const char *const a[] = { "blitz2:CORPUS:blitz2", "Blitz3:CORPUS:Blitz3" };
        const char *const g[] = { "-s", "CORPUS:src/test.ab3", "-e", "CORPUS:out/test", "-r" };

        c.libs_dir = "/b/tools/mathffplib/libs";
        c.assigns = a;
        c.nassigns = 2;
        c.args = g;
        c.nargs = 5;
        c.cwd = "CORPUS:src";
        CHECK(argv_of(c) == std::vector<std::string>{
                                "/bin/volamos", "--no-config", "--volumes-dir", "/w/clib/emu/volamos-sys",
                                "--libs-dir", "/b/tools/mathffplib/libs", "-V", "CORPUS:/w/clib/vol", "-V",
                                "TEST:/w/clib/emu/volamos-test", "-a", "blitz2:CORPUS:blitz2", "-a",
                                "Blitz3:CORPUS:Blitz3", "--cwd", "CORPUS:src", "--stack", "40000", "--timeout",
                                "120", "/w/clib/vol/blitz2/blitz2", "-s", "CORPUS:src/test.ab3", "-e",
                                "CORPUS:out/test", "-r" });
    }
}

// one call of the fake with the variables set (NAME=VALUE...); its end in r
static void call(const std::string &dir, std::initializer_list<std::pair<const char *, const char *>> vars,
                 struct volamos_result &r, const char *program = FAKE_VOLAMOS_DIR "/volamos",
                 unsigned host_limit = 0, unsigned timeout = 60)
{
    const char *const assigns[] = { "blitz2:CORPUS:blitz2" };
    const char *const args[] = { "CORPUS:jobs" };
    std::string out = dir + "/blitz2.out", log = dir + "/volamos.log", sys = dir + "/sys";
    struct volamos_call c = {};

    clean_env();
    for (auto &v : vars)
        setenv(v.first, v.second, 1);
    c.volamos = program;
    c.sys_dir = sys.c_str();
    c.volume = "CORPUS";
    c.volume_dir = dir.c_str();
    c.assigns = assigns;
    c.nassigns = 1;
    c.stack = 40000;
    c.timeout = timeout;
    c.host_limit = host_limit;
    c.program = "/w/blitz2";
    c.args = args;
    c.nargs = 1;
    c.out = out.c_str();
    c.log = log.c_str();
    volamos_run(&c, &r);
    clean_env();
}

TEST_CASE("the ends of a call", "[volamos]")
{
    std::string d = tmpdir(), out = d + "/blitz2.out", log = d + "/volamos.log";
    struct volamos_result r;

    // exit 0: done, rc=0 behind the compiler's output; the arguments as built
    call(d, { { "FAKE_VOLAMOS_STDOUT", "compiled\n" }, { "FAKE_VOLAMOS_ARGS", (d + "/args").c_str() } }, r);
    CHECK(r.end == VOLAMOS_DONE);
    CHECK(r.rc == 0);
    CHECK(r.seconds >= 0);
    CHECK(read_text(out) == "compiled\nrc=0\n");
    CHECK(read_text(d + "/args") == "--no-config\n--volumes-dir\n" + d + "/sys\n-V\nCORPUS:" + d +
                                        "\n-a\nblitz2:CORPUS:blitz2\n--stack\n40000\n--timeout\n60\n/w/blitz2\n"
                                        "CORPUS:jobs\n");
    // exit 5: the compiler's return code
    call(d, { { "FAKE_VOLAMOS_STDOUT", "error\n" }, { "FAKE_VOLAMOS_EXIT", "5" } }, r);
    CHECK(r.end == VOLAMOS_DONE);
    CHECK(r.rc == 5);
    CHECK(read_text(out) == "error\nrc=5\n");
    CHECK(std::string(volamos_end_name(r.end)) == "done");
    // 97: the time limit, no rc= line
    call(d, { { "FAKE_VOLAMOS_STDOUT", "half" }, { "FAKE_VOLAMOS_EXIT", "97" } }, r);
    CHECK(r.end == VOLAMOS_TIMEOUT);
    CHECK(read_text(out) == "half");
    CHECK(std::string(volamos_end_name(r.end)) == "timeout");
    // 98: failed, volamos' message kept in the log
    call(d, { { "FAKE_VOLAMOS_STDERR", "unhandled library call\n" }, { "FAKE_VOLAMOS_EXIT", "98" } }, r);
    CHECK(r.end == VOLAMOS_FAILED);
    CHECK(std::string(r.why) == "exit 98");
    CHECK(read_text(log) == "unhandled library call\n");
    CHECK(std::string(volamos_end_name(r.end)) == "failed");
    // a signal: failed
    call(d, { { "FAKE_VOLAMOS_SIGNAL", "9" } }, r);
    CHECK(r.end == VOLAMOS_FAILED);
    CHECK(std::string(r.why) == "signal 9");
    // a program that cannot start: failed
    call(d, {}, r, "/nonexistent-dir/volamos");
    CHECK(r.end == VOLAMOS_FAILED);
    CHECK(std::string(r.why).rfind("cannot start: ", 0) == 0);
    // a call still running at its host limit: killed there, slow (the emulator compiles instead)
    call(d, { { "FAKE_VOLAMOS_SLEEP", "30" }, { "FAKE_VOLAMOS_EXIT", "0" } }, r, FAKE_VOLAMOS_DIR "/volamos", 1);
    CHECK(r.end == VOLAMOS_SLOW);
    CHECK(r.seconds >= 1.0);
    CHECK(r.seconds < 10.0);
    CHECK(std::string(r.why) == "longer than the host limit of 1 s");
    CHECK(std::string(volamos_end_name(r.end)) == "slow");
    // one that ends before its host limit: done as without the limit
    call(d, { { "FAKE_VOLAMOS_EXIT", "5" } }, r, FAKE_VOLAMOS_DIR "/volamos", 10);
    CHECK(r.end == VOLAMOS_DONE);
    CHECK(r.rc == 5);
    // a host limit at or above --timeout is not used: volamos' own limit ends the call (97)
    call(d, { { "FAKE_VOLAMOS_SLEEP", "2" }, { "FAKE_VOLAMOS_EXIT", "97" } }, r, FAKE_VOLAMOS_DIR "/volamos", 1, 1);
    CHECK(r.end == VOLAMOS_TIMEOUT);
    // FAKE_VOLAMOS_MATCH: the settings act only on the call whose arguments hold the text
    call(d, { { "FAKE_VOLAMOS_EXIT", "98" }, { "FAKE_VOLAMOS_MATCH", "/prev/" } }, r);
    CHECK(r.end == VOLAMOS_DONE);
    call(d, { { "FAKE_VOLAMOS_EXIT", "98" }, { "FAKE_VOLAMOS_MATCH", "CORPUS:jobs" } }, r);
    CHECK(r.end == VOLAMOS_FAILED);
    // FAKE_VOLAMOS_REAL: a call the match does not hit runs that program (here echo)
    call(d, { { "FAKE_VOLAMOS_MATCH", "/prev/" }, { "FAKE_VOLAMOS_REAL", "/bin/echo" } }, r);
    CHECK(r.end == VOLAMOS_DONE);
    CHECK(read_text(out).rfind("--no-config --volumes-dir ", 0) == 0);
    // FAKE_VOLAMOS_TOUCH: a file of the volume
    call(d, { { "FAKE_VOLAMOS_TOUCH", "CORPUS:made" } }, r);
    CHECK(access((d + "/made").c_str(), F_OK) == 0);
    for (const char *f : { "/blitz2.out", "/volamos.log", "/args", "/made" })
        unlink((d + f).c_str());
    rmdir(d.c_str());
}

TEST_CASE("the host slots", "[volamos]")
{
    std::string d = tmpdir(), max = d + "/max";
    double waited = -1;
    auto put = [&](const char *text) {
        FILE *f = fopen(max.c_str(), "w");

        REQUIRE(f != nullptr);
        fputs(text, f);
        fclose(f);
    };

    clean_env();
    // the limit: the default, the file max, BB2C_VOLAMOS_MAX before it; broken values give the default
    CHECK(volamos_slot_max(d.c_str()) == VOLAMOS_SLOTS_DEFAULT);
    put(" 3\n");
    CHECK(volamos_slot_max(d.c_str()) == 3);
    for (const char *bad : { "0\n", "x\n", "3 4\n", "65\n" }) {
        put(bad);
        CHECK(volamos_slot_max(d.c_str()) == VOLAMOS_SLOTS_DEFAULT);
    }
    put("1\n");
    setenv(VOLAMOS_MAX_ENV, "5", 1);
    CHECK(volamos_slot_max(d.c_str()) == 5);
    setenv(VOLAMOS_MAX_ENV, "many", 1);
    CHECK(volamos_slot_max(d.c_str()) == VOLAMOS_SLOTS_DEFAULT);
    // 0: no limit, every take succeeds at once
    setenv(VOLAMOS_MAX_ENV, "0", 1);
    {
        int a = volamos_slot_take(d.c_str(), 0, &waited), b = volamos_slot_take(d.c_str(), 0, &waited);

        CHECK(a >= 0);
        CHECK(b >= 0);
        close(a);
        close(b);
    }
    unsetenv(VOLAMOS_MAX_ENV);
    // one slot (the file max): the second take without wait is refused (EAGAIN)
    {
        int a = volamos_slot_take(d.c_str(), 0, &waited), b;

        CHECK(a >= 0);
        CHECK(waited >= 0.0);
        errno = 0;
        b = volamos_slot_take(d.c_str(), 0, &waited);
        CHECK(b == -1);
        CHECK(errno == EAGAIN);
        // with wait: the slot freed after 0.5 s by another thread is taken, the wait measured
        std::thread t([a] {
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
            close(a);
        });
        b = volamos_slot_take(d.c_str(), 1, &waited);
        t.join();
        CHECK(b >= 0);
        CHECK(waited >= 0.4);
        CHECK(waited < 10.0);
        close(b);
    }
    // the default directory names the runtime directory
    {
        const char *old = getenv("XDG_RUNTIME_DIR");
        std::string keep = old ? old : "";
        char *sd;

        setenv("XDG_RUNTIME_DIR", "/run/user/test", 1);
        sd = volamos_slot_dir();
        if (old)
            setenv("XDG_RUNTIME_DIR", keep.c_str(), 1);
        else
            unsetenv("XDG_RUNTIME_DIR");
        CHECK(sd != nullptr);
        CHECK(std::string(sd ? sd : "") == "/run/user/test/volamos-slots");
        free(sd);
    }
    unlink(max.c_str());
    unlink((d + "/slot-0.lock").c_str());
    rmdir(d.c_str());
}
