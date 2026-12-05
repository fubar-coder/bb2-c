/*
 * test_amiga_emulation_crash - the crash check (amiga_emulation.h, "The
 * crash check") in the mode on: a program that crashes ends its session
 * with AMIGA_EMULATION_CRASH about the grace after the crash, long before
 * the time limit, and the session's statistics hold the record; a program
 * that handles its own exception, a recoverable alert without
 * end_on_alert and a session without the check end as before.  The
 * programs are hunk files from memory, put into TEST: before the start.
 * Exit 77 (skipped) without Amiberry or the emulation data.
 */
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ftw.h>
#include <initializer_list>
#include <snitch/snitch.hpp>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
extern "C" {
#include "amiga_emulation.h"
}

/* the program: one code hunk of the words */
static int write_prog(const char *path, std::initializer_list<uint16_t> words)
{
    std::vector<uint16_t> code(words);
    std::vector<uint32_t> hunk;
    FILE *f = fopen(path, "wb");
    int ok = f != nullptr;

    if (code.size() & 1)
        code.push_back(0x4E71);         /* nop: whole longs */
    hunk = { 0x000003F3, 0, 1, 0, 0, (uint32_t)(code.size() / 2), 0x000003E9, (uint32_t)(code.size() / 2) };
    for (size_t i = 0; i < code.size(); i += 2)
        hunk.push_back((uint32_t)code[i] << 16 | code[i + 1]);
    hunk.push_back(0x000003F2);
    for (size_t i = 0; ok && i < hunk.size(); i++) {
        unsigned char b[4] = { (unsigned char)(hunk[i] >> 24), (unsigned char)(hunk[i] >> 16),
                               (unsigned char)(hunk[i] >> 8), (unsigned char)hunk[i] };

        ok = fwrite(b, 1, 4, f) == 4;
    }
    if (f && fclose(f))
        ok = 0;
    return ok;
}

static int rm_entry(const char *path, const struct stat *st, int flag, struct FTW *ftw)
{
    (void)st; (void)flag; (void)ftw;
    remove(path);
    return 0;
}

static std::string read_text(const char *dir, const char *name)
{
    std::string path = std::string(dir) + "/" + name, text;
    FILE *f = fopen(path.c_str(), "rb");
    char buf[4096];
    size_t n;

    if (!f)
        return text;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        text.append(buf, n);
    fclose(f);
    return text;
}

static int exists_in(const char *dir, const char *name)
{
    struct stat st;

    return !stat((std::string(dir) + "/" + name).c_str(), &st);
}

/* the programs */
#define MOVEQ0_RTS 0x7000, 0x4E75
/* moveq #0,d0; divu.w d0,d1 */
#define DIV0 { 0x7000, 0x82C0, MOVEQ0_RTS }
/* divu.w #0,d0: the first instruction */
#define DIV0_FIRST { 0x80FC, 0x0000, MOVEQ0_RTS }
/* move.w $0001.w,d0: an address error on a 68000 */
#define ODD { 0x3038, 0x0001, MOVEQ0_RTS }
/* the same with the task's own trap code, which resumes behind it:
     move.l 4.w,a6; move.l ThisTask(a6),a1; lea handler(pc),a0
     move.l tc_TrapCode(a1),-(sp); move.l a0,tc_TrapCode(a1)
     move.w $0001.w,d0
   cont: move.l 4.w,a6; move.l ThisTask(a6),a1; move.l (sp)+,tc_TrapCode(a1)
     moveq #0,d0; rts
   handler: addq.l #4,sp (the vector number); addq.l #8,sp (the 68000's
     group 0 words); lea cont(pc),a0; move.l a0,2(sp); rte */
#define OWN_ODD { 0x2C78, 0x0004, 0x226E, 0x0114, 0x41FA, 0x001E, 0x2F29, 0x0032, 0x2348, 0x0032, \
                  0x3038, 0x0001, 0x2C78, 0x0004, 0x226E, 0x0114, 0x235F, 0x0032, MOVEQ0_RTS, \
                  0x588F, 0x508F, 0x41FA, 0xFFEA, 0x2F48, 0x0002, 0x4E73 }
/* move.l #CODE,d7; move.l 4.w,a6; jsr Alert(a6) */
#define ALERT(hi, lo) { 0x2E3C, hi, lo, 0x2C78, 0x0004, 0x4EAE, 0xFF94, MOVEQ0_RTS }

struct run {
    const char *what;
    const char *machine;
    int cold;
    const char *script;
    unsigned timeout;
    int crash_check, end_on_alert;
    unsigned grace;
    enum amiga_emulation_status want;
    struct amiga_emulation_stats st;
    std::string log, txt, work;
};

static void put_progs(const std::string &test)
{
    CHECK(write_prog((test + "/div0").c_str(), DIV0));
    CHECK(write_prog((test + "/div0first").c_str(), DIV0_FIRST));
    CHECK(write_prog((test + "/odd").c_str(), ODD));
    CHECK(write_prog((test + "/ownodd").c_str(), OWN_ODD));
    CHECK(write_prog((test + "/deadalert").c_str(), ALERT(0x8100, 0x0005)));
    CHECK(write_prog((test + "/recalert").c_str(), ALERT(0x0100, 0x000F)));
}

/* one session; the result in r */
static void session(run &r)
{
    struct amiga_emulation_params p = {};
    struct amiga_emulation *e;
    const char *tmp = getenv("TMPDIR");
    char work[4096], err[300];

    snprintf(work, sizeof work, "%s/amiga-emulation-crash-XXXXXX", tmp && *tmp ? tmp : "/tmp");
    REQUIRE(mkdtemp(work) != nullptr);
    CHECK(mkdir((std::string(work) + "/test").c_str(), 0700) == 0);
    put_progs(std::string(work) + "/test");
    p.machine = r.machine;
    p.cold = r.cold;
    p.script = r.script;
    p.timeout = r.timeout;
    p.work_dir = work;
    p.crash_check = r.crash_check;
    p.crash_grace = r.grace;
    p.end_on_alert = r.end_on_alert;
    e = amiga_emulation_start(&p, err, sizeof err);
    if (!e) {
        fprintf(stderr, "skipped: %s\n", err);
        nftw(work, rm_entry, 16, FTW_DEPTH | FTW_PHYS);
        std::exit(77);          // skipped (the exit status of ctest SKIP_RETURN_CODE)
    }
    amiga_emulation_join(e);
    amiga_emulation_get_stats(e, &r.st);
    r.log = read_text(work, "snapshot.log");
    r.txt = read_text(work, "timeout.txt");
    r.work = work;
    if (r.st.status != r.want)
        fprintf(stderr, "test_amiga_emulation_crash: %s: %s after %.2f s (limit %u, %s), files in %s\n"
                "snapshot.log:\n%s\ntimeout.txt:\n%s\n",
                r.what, amiga_emulation_status_name(r.st.status), r.st.timed, r.st.timeout,
                amiga_emulation_snapshot_use_name(r.st.snapshot), work, r.log.c_str(), r.txt.c_str());
    CHECK(r.st.status == r.want);
    amiga_emulation_free(e);
}

static void clean(run &r)
{
    if (!snitch::impl::get_current_test().failures && !r.work.empty())
        nftw(r.work.c_str(), rm_entry, 16, FTW_DEPTH | FTW_PHYS);
}

TEST_CASE("amiga_emulation_crash: a crash ends the session", "[amiga_emulation_crash]")
{
    setenv("AMIGA_EMULATION_CRASH_CHECK", "on", 1);
    setenv("AMIGA_EMULATION_TIMEOUT_STATE", "1", 1);

    /* a division by zero in a CLI program (a1200): vector 5, the crash
       about the grace after the program's start, the requester's time
       included; timeout.txt with the record */
    {
        run r = { "div0", nullptr, 0, "Echo \"before\" >TEST:before.txt\nTEST:div0\nEcho \"after\" >TEST:after.txt\n",
                  60, 0, 0, 0, AMIGA_EMULATION_CRASH, {}, {}, {}, {} };

        session(r);
        CHECK(r.st.timed < r.st.timeout / 2.0);
        CHECK((r.st.crashed && r.st.vector == 5 && !r.st.alert && !r.st.has_fault_address));
        CHECK(!strcmp(r.st.task, "Initial CLI"));
        CHECK(exists_in((r.work + "/test").c_str(), "before.txt"));
        CHECK(!exists_in((r.work + "/test").c_str(), "after.txt"));
        CHECK(exists_in(r.work.c_str(), "timeout.png"));
        CHECK(!strncmp(r.txt.c_str(), "end: crash\ncrash: vector 5 at PC ", 33));
        CHECK(r.log.find("crash: vector 5 at PC ") != std::string::npos);
        clean(r);
    }
    /* a job that crashes in its first instruction after a restore: the
       check is armed before the job is written (an a1200 session of the
       same configuration ran above: restored, or saved and restored) */
    {
        run r = { "div0 first", nullptr, 0, "TEST:div0first\n", 60, 0, 0, 0, AMIGA_EMULATION_CRASH, {}, {}, {}, {} };

        session(r);
        CHECK((r.st.snapshot == AMIGA_EMULATION_SNAP_RESTORED || r.st.snapshot == AMIGA_EMULATION_SNAP_FIRST_SAVE));
        CHECK((r.st.crashed && r.st.vector == 5));
        clean(r);
    }
    /* an address error on the a500 (cold): vector 3, fault address 1; the
       boot's CPU detection (an illegal instruction) let go on */
    {
        run r = { "odd a500", "a500", 1, "TEST:odd\n", 60, 0, 0, 0, AMIGA_EMULATION_CRASH, {}, {}, {}, {} };

        session(r);
        CHECK(r.st.timed < r.st.timeout / 2.0);
        CHECK((r.st.crashed && r.st.vector == 3 && r.st.has_fault_address && r.st.fault_address == 1));
        CHECK(r.log.find("stops let go on") != std::string::npos);
        clean(r);
    }
    /* the program's own trap code takes the address error: no crash */
    {
        run r = { "own trap code", "a500", 1, "TEST:ownodd\nEcho >TEST:own.txt \"rc\"\n", 60, 0, 0, 0,
                  AMIGA_EMULATION_DONE, {}, {}, {}, {} };

        session(r);
        CHECK(!r.st.crashed);
        CHECK(exists_in((r.work + "/test").c_str(), "own.txt"));
        CHECK(r.log.find("the program's trap code") != std::string::npos);
        clean(r);
    }
    /* a dead-end alert: a crash with its code */
    {
        run r = { "dead-end alert", nullptr, 0, "TEST:deadalert\n", 60, 0, 0, 0, AMIGA_EMULATION_CRASH, {}, {}, {}, {} };

        session(r);
        CHECK(r.st.timed < r.st.timeout / 2.0);
        CHECK((r.st.crashed && !r.st.vector && r.st.alert == 0x81000005ul));
        CHECK(!strncmp(r.txt.c_str(), "end: crash\ncrash: alert 81000005, task ", 39));
        clean(r);
    }
    /* a recoverable alert: the job goes on (3.1 shows it for about 11 s);
       with end_on_alert it is a crash */
    {
        run r = { "recoverable alert", nullptr, 0, "TEST:recalert\nEcho >TEST:after.txt \"after\"\n", 60, 0, 0, 0,
                  AMIGA_EMULATION_DONE, {}, {}, {}, {} };

        session(r);
        CHECK(!r.st.crashed);
        CHECK(exists_in((r.work + "/test").c_str(), "after.txt"));
        CHECK(r.log.find("recoverable alert 0100000F") != std::string::npos);
        clean(r);
    }
    {
        run r = { "recoverable alert, end_on_alert", nullptr, 0, "TEST:recalert\nEcho >TEST:after.txt \"after\"\n", 60,
                  0, 1, 0, AMIGA_EMULATION_CRASH, {}, {}, {}, {} };

        session(r);
        CHECK((r.st.crashed && r.st.alert == 0x0100000Ful));
        CHECK(r.st.timed < 11);
        clean(r);
    }
    /* a session without the check: the crashed program waits until the
       limit */
    {
        run r = { "check off", nullptr, 0, "TEST:div0\n", 15, 1, 0, 0, AMIGA_EMULATION_TIMEOUT, {}, {}, {}, {} };

        session(r);
        CHECK(!r.st.crashed);
        CHECK(r.st.timed >= 15);
        CHECK(!strncmp(r.txt.c_str(), "end: timeout\n", 13));
        clean(r);
    }
    /* a child crashes, the job ends within the grace: done, the record
       kept */
    {
        run r = { "done in the grace", nullptr, 0, "Run >NIL: TEST:div0\nWait 3\n", 60, 0, 0, 10,
                  AMIGA_EMULATION_DONE, {}, {}, {}, {} };

        session(r);
        CHECK((r.st.crashed && r.st.vector == 5));
        clean(r);
    }
}
