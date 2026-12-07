/*
 * ffpref check-library - the port's mathffp.library (tools/mathffplib)
 * against the reference data: the generator ffpgen (amiga/ffpgen.c) loads
 * the library file itself (-l) and writes its results as text, which is
 * compared with tests/data/ffp-rom-reference.bin (ffpref_diff).  Run under
 * volamos when it is usable (tools/lib/volamos), else in the emulator
 * (amiga_run, the default machine); both run the same program with the same
 * arguments.  Prints which runtime ran it (a CONFIG line like the host
 * compiles of the tests).
 */
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#include "cli.hpp"
#include "cmd_library.hpp"
extern "C" {
#include "ffpref.h"
#include "volamos.h"
}

namespace fs = std::filesystem;

static bool read_file(const std::string &path, std::string &text)
{
    FILE *f = std::fopen(path.c_str(), "rb");
    char buf[65536];
    size_t n;

    if (!f)
        return false;
    text.clear();
    while ((n = std::fread(buf, 1, sizeof buf, f)) > 0)
        text.append(buf, n);
    bool ok = !std::ferror(f);
    std::fclose(f);
    return ok;
}

/* the first lines of a file, indented (what the program or volamos said) */
static void show(const std::string &path, const char *what)
{
    std::string t;
    size_t pos = 0;

    if (!read_file(path, t) || t.empty())
        return;
    std::printf("%s:\n", what);
    for (int n = 0; n < 12 && pos < t.size(); n++) {
        size_t e = t.find('\n', pos);

        if (e == std::string::npos)
            e = t.size();
        std::printf("  %s\n", t.substr(pos, e - pos).c_str());
        pos = e + 1;
    }
}

/* runs argv, waits; -1 = cannot start, else the exit status (128 + signal) */
static int run(const std::vector<std::string> &args)
{
    std::vector<char *> argv;
    pid_t pid;
    int st;

    for (const auto &a : args)
        argv.push_back(const_cast<char *>(a.c_str()));
    argv.push_back(nullptr);
    std::fflush(stdout);
    pid = fork();
    if (pid < 0)
        return -1;
    if (!pid) {
        execv(argv[0], argv.data());
        _exit(127);
    }
    if (waitpid(pid, &st, 0) < 0)
        return -1;
    return WIFEXITED(st) ? WEXITSTATUS(st) : 128 + WTERMSIG(st);
}

int check_library(const std::string &me, const std::string &ffpgen, const std::string &library,
                  const std::string &reference, const std::string &amiga_run, const std::string &work)
{
    std::error_code ec;
    fs::path w = fs::absolute(work), vol = w / "test";
    std::string text, err(400, 0), msg(400, 0);
    int rc = -1;
    bool done = false;
    const struct volamos_probe *vp = volamos_available();

    fs::remove_all(w, ec);
    fs::create_directories(vol, ec);
    fs::copy_file(ffpgen, vol / "ffpgen", ec);
    if (!ec)
        fs::copy_file(library, vol / "mathffp.library", ec);
    if (ec) {
        std::fprintf(stderr, "%s: cannot stage %s: %s\n", me.c_str(), w.c_str(), ec.message().c_str());
        return 1;
    }
    fs::permissions(vol / "ffpgen", fs::perms::owner_exec, fs::perm_options::add, ec);

    std::string outfile = (vol / "ffpgen.out").string(), why = vp->why;
    if (vp->usable) {
        std::string sys = (w / "volamos-sys").string(), log = (w / "volamos.log").string(), prog = (vol / "ffpgen").string();
        const char *args[] = { "-l", "TEST:mathffp.library", "TEST:ffp-lib.txt" };
        struct volamos_call c = {};
        struct volamos_result r;
        char *slot_dir = volamos_slot_dir();
        double waited = 0;
        int slot = slot_dir ? volamos_slot_take(slot_dir, 1, &waited) : -1;
        std::string vdir = vol.string();

        c.volamos = vp->path;
        c.sys_dir = sys.c_str();
        c.volume = "TEST";
        c.volume_dir = vdir.c_str();
        c.libs_dir = nullptr;   /* the program loads the file itself: the same in both runtimes */
        c.stack = 65536;
        c.timeout = 600;
        c.program = prog.c_str();
        c.args = args;
        c.nargs = 3;
        c.out = outfile.c_str();
        c.log = log.c_str();
        volamos_run(&c, &r);
        if (slot >= 0)
            close(slot);
        std::free(slot_dir);
        if (r.end == VOLAMOS_DONE) {
            std::printf("ffplib: CONFIG: volamos (host), %.1f s\n", r.seconds);
            rc = r.rc;
            done = true;
        } else {
            why = std::string("volamos ") + volamos_end_name(r.end) + ": " + r.why;
            show(log, "volamos log");
        }
    }
    if (!done) {
        std::string script = (w / "run.script").string();
        FILE *f;

        std::printf("ffplib: CONFIG: emulator (%s)\n", why.c_str());
        if (amiga_run.empty()) {
            std::fprintf(stderr, "%s: no emulator runner (--amiga-run)\n", me.c_str());
            return 1;
        }
        f = std::fopen(script.c_str(), "w");
        if (!f) {
            std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), script.c_str(), std::strerror(errno));
            return 1;
        }
        std::fputs("TEST:ffpgen -l TEST:mathffp.library TEST:ffp-lib.txt >TEST:ffpgen.out\n"
                   "Echo \"rc=$RC\" >TEST:rc.txt\n", f);
        std::fclose(f);
        int st = run({ amiga_run, "--timeout", "900", "--dir", w.string(), script });
        if (st == 77) {
            std::printf("ffplib: no emulator, no usable volamos: skipped\n");
            return 77;
        }
        std::string rcs;

        if (st || !read_file((vol / "rc.txt").string(), rcs) || rcs.compare(0, 3, "rc=")) {
            std::fprintf(stderr, "%s: the emulator run failed (amiga_run %d, %s)\n", me.c_str(), st, w.c_str());
            show(outfile, "ffpgen");
            return 1;
        }
        rc = std::atoi(rcs.c_str() + 3);
    }
    show(outfile, "ffpgen");
    if (rc) {
        std::fprintf(stderr, "%s: ffpgen failed (return code %d)\n", me.c_str(), rc);
        return 1;
    }

    struct ffpref got, want;
    std::string bin;

    if (!read_file((vol / "ffp-lib.txt").string(), text)) {
        std::fprintf(stderr, "%s: ffpgen wrote no ffp-lib.txt\n", me.c_str());
        return 1;
    }
    if (ffpref_parse(text.data(), text.size(), &got, err.data(), err.size())) {
        std::fprintf(stderr, "%s: ffp-lib.txt: %s\n", me.c_str(), err.c_str());
        return 1;
    }
    if (!read_file(reference, bin)) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), reference.c_str(), std::strerror(errno));
        ffpref_free(&got);
        return 1;
    }
    if (ffpref_read(reinterpret_cast<const unsigned char *>(bin.data()), bin.size(), &want, err.data(), err.size())) {
        std::fprintf(stderr, "%s: %s: %s\n", me.c_str(), reference.c_str(), err.c_str());
        ffpref_free(&got);
        return 1;
    }
    int d = ffpref_diff(&got, &want, msg.data(), msg.size());

    if (d)
        std::fprintf(stderr, "%s: the library differs from the reference: %s\n", me.c_str(), msg.c_str());
    else
        std::printf("ffplib: the library's results equal the reference (%zu operands, %zu pairs, %zu SPFlt values)\n",
                    got.nun, got.nbin, got.nflt);
    ffpref_free(&got);
    ffpref_free(&want);
    return d;
}
