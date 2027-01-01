/*
 * amiga_emulation.c - run an AmigaDOS script in Amiberry for tests, see
 * amiga_emulation.h.
 */
#define _XOPEN_SOURCE 700       /* mkdtemp, nftw, setenv, kill, setpgid */
#define _DEFAULT_SOURCE         /* MAP_ANONYMOUS, syscall */
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ftw.h>
#include <poll.h>
#include <signal.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/file.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#ifdef __linux__
#include <linux/sched.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/syscall.h>
#endif
#include "amiga_emulation.h"

#ifndef AMIGA_EMULATION_DIR_DEFAULT
#define AMIGA_EMULATION_DIR_DEFAULT "amiga-emulation"
#endif

/* the templates, 0-terminated */
static const char default_uae[] = {
#embed "default.uae"
    , 0
};
static const char a500_uae[] = {
#embed "a500.uae"
    , 0
};
static const char a600_uae[] = {
#embed "a600.uae"
    , 0
};

static const struct amiga_emulation_option a500_68010[] = {
    { "cpu_type", "68010" },
    { "cpu_model", "68010" },
};

/* an A500+ with Kickstart 2.04 (37.175) and Workbench 2.1 (the RDB
   hardfile of the setup, DOS\3 from the ROM's FFS): the a500's 68000 and
   memory, the full ECS chipset of the A500+ */
static const struct amiga_emulation_option a500_204[] = {
    { "kickstart_rom_file", "@EMULATION_DIR@/amiga-os-204.rom" },
    { "chipset", "ecs" },
    { "chipset_compatible", "A500+" },
    { "hardfile2", "ro,DH0:@EMULATION_DIR@/workbench-211.hdf,0,0,0,512,0,,uae0" },
    { "uaehf0", "hdf,ro,DH0:@EMULATION_DIR@/workbench-211.hdf,0,0,0,512,0,,uae0" },
};

/* the machines (amiga_emulation.h); the first is the default */
static const struct machine {
    const char *name;
    const char *template_text;
    const struct amiga_emulation_option *changes;   /* to the template */
    size_t nchanges;
    int kickstart;                                  /* exec's version */
} machines[] = {
    { "a1200", default_uae, NULL, 0, 40 },
    { "a500", a500_uae, NULL, 0, 34 },
    { "a500-68010", a500_uae, a500_68010, sizeof a500_68010 / sizeof a500_68010[0], 34 },
    { "a500-204", a500_uae, a500_204, sizeof a500_204 / sizeof a500_204[0], 37 },
    { "a600", a600_uae, NULL, 0, 40 },
};

static const struct machine *find_machine(const char *name)
{
    size_t i;

    if (!name)
        return machines;
    for (i = 0; i < sizeof machines / sizeof machines[0]; i++)
        if (!strcmp(machines[i].name, name))
            return machines + i;
    return NULL;
}

int amiga_emulation_machine_known(const char *name)
{
    return find_machine(name) != NULL;
}

int amiga_emulation_machine_kickstart(const char *name)
{
    const struct machine *m = find_machine(name);

    return m ? m->kickstart : 0;
}

const struct amiga_emulation_option amiga_emulation_rtg[] = {
    { "gfxcard_size", "16" },
    { "gfxcard_type", "ZorroIII" },
    { "hardfile2", "ro,DH0:@EMULATION_DIR@/workbench-311-rtg.hdf,32,1,2,512,0,,uae0" },
    { "uaehf0", "hdf,ro,DH0:@EMULATION_DIR@/workbench-311-rtg.hdf,32,1,2,512,0,,uae0" },
};
const size_t amiga_emulation_rtg_count = sizeof amiga_emulation_rtg / sizeof amiga_emulation_rtg[0];

#define DONE_FILE   "run.done"
#define STARTED_FILE "run.started" /* the job's start in a session without SNAP: (the crash check) */
/* TEST:run.done is written after the script's other commands, but it does
   not say that Amiberry has handed all of their writes to the host: the
   TEST: directory is the host's, and a file the script wrote and closed can
   still be cut (a capture of 131072 bytes of 173621 was seen under heavy
   load) if Amiberry is killed right after run.done.  So a session that is
   done ends like this: Amiberry gets QUIT (not in snapshot mode) and a
   short grace, then SIGTERM, which it answers by closing down (0.2 to 0.7 s
   on a loaded machine, more under heavier load); SIGKILL only if it has
   not ended after DONE_GRACE.  What holds once the session has ended
   (amiga_emulation_join) is that Amiberry has ended by itself, not by
   SIGKILL, unless it hung; at run.done alone nothing is guaranteed.  Amiberry 8.4
   acknowledges QUIT ("IPC: Received QUIT") but often does not end within
   10 s, hence the SIGTERM after a short time. */
#define QUIT_GRACE  1           /* seconds between QUIT and SIGTERM */
#define KILL_GRACE  1           /* seconds between SIGTERM and SIGKILL (failed sessions) */
#define DONE_GRACE  10          /* the same for a session that is done: bounded, rarely used up */
#define SUP_STOP_GRACE 5        /* seconds amiga_emulation_free gives a supervisor */
#define CPU_POLL    1           /* seconds between the supervisor's GET_CPU_REGS */
#define CPU_REPLY   2           /* seconds it waits for the answer */
#define WAIT_ANY_STEP 50        /* ms between the checks of amiga_emulation_wait_any */

/* the first crash of a session (the crash check, amiga_emulation.h) */
struct crash_record {
    int crashed;
    unsigned vector;            /* 0: an alert */
    unsigned long alert;        /* 0: an exception */
    unsigned long pc;
    int has_fault_address;
    unsigned long fault_address;
    char task[32];
};

/* What a session's supervisor (the process that drives the session, see
   amiga_emulation_start) shares with the caller: a MAP_SHARED page.  Times
   in microseconds of CLOCK_MONOTONIC (the same clock in every process). */
struct shared {
    atomic_int finished;        /* the supervisor has ended the session */
    atomic_int status;          /* enum amiga_emulation_status */
    atomic_int snap_use;        /* enum amiga_emulation_snapshot_use */
    atomic_int hung;            /* the end was the hang check's (hang_after) */
    atomic_int pgid;            /* the process group of the running Amiberry, 0: none */
    atomic_llong launched;      /* the last start of Amiberry, 0: none yet */
    atomic_llong end;           /* the end of the session */
    struct crash_record crash;  /* written before finished is set */
};
/* lock-free, else the atomics would not work between processes */
static_assert(ATOMIC_INT_LOCK_FREE == 2 && ATOMIC_LLONG_LOCK_FREE == 2,
              "amiga_emulation: the shared state needs lock-free atomics");

struct amiga_emulation {
    pid_t pid;                  /* Amiberry, also its process group (the supervisor's) */
    pid_t sup;                  /* the supervisor (the caller's handle), 0 in the supervisor */
    int sup_reaped;             /* the caller has reaped the supervisor */
    struct shared *sh;          /* NULL before the supervisor's start */
    double deadline;            /* monotonic seconds */
    char *work_dir;
    char *test_dir;
    char *runtime_dir;          /* XDG_RUNTIME_DIR */
    char *home_dir;             /* AMIBERRY_HOME_DIR (amiberry_home) */
    char *socket_path;
    int own_work_dir;
    int check_version;          /* the Amiberry in PATH: its version is checked */
    int joined;
    int exited;                 /* waitpid has reaped the process */
    int slot;                   /* the locked slot file, -1: none; the caller
                                   holds it until the supervisor runs, then
                                   only the supervisor */
    char *slot_lock;            /* its path, NULL without a slot index */
    int counted;                /* counted in active_runs */
    double shots;               /* $AMIGA_EMULATION_SHOTS: seconds between screenshots */
    unsigned nshots;
    double next_shot;
    int timeout_state;          /* $AMIGA_EMULATION_TIMEOUT_STATE: the state at the limit */
    /* the halt check (supervise): the last answer of GET_CPU_REGS ("": none
       since Amiberry's start) and the answers in a row that showed the CPU
       halted */
    char cpu_regs[1024];
    unsigned cpu_halted;
    double next_cpu_poll;
    enum amiga_emulation_status status;
    /* snapshot mode (amiga_emulation.h) */
    /* SNAP_STARTING: a session without a snapshot of a configuration used
       once (amiga_emulation.h): booted with the prologue, the job is
       there, waits for SNAP:started */
    enum { SNAP_OFF, SNAP_CREATING, SNAP_RESTORING, SNAP_STARTING, SNAP_RUNNING } snap;
    unsigned saves;             /* states this session has saved (a restore of
                                   one that gets no start saves again) */
    char *slot_dir;             /* slot-K */
    char *ctl_dir;              /* slot-K/ctl, SNAP: */
    char *snap_path;            /* slot-K/snap-OWNER-ID-KEY.uss */
    unsigned long long snap_key, snap_owner, snap_id;
    char *real_test_dir;        /* the real paths of TEST: and the mounts */
    char **mount_dirs;
    size_t nmounts;
    unsigned char *mount_rw;    /* mount I is writable */
    char *cold_cfg;             /* the configuration without snapshot */
    char *job;                  /* the test's script (run.script without snapshot) */
    double ready_at, restore_until;
    unsigned timeout;
    unsigned hang_after;        /* params.hang_after */
    char *hang_arm;             /* params.hang_arm (own copy), NULL = counts from the start */
    struct amiga_emulation_quiet quiet;     /* the hang check */
    double next_quiet;
    int hung;                   /* the session ended by the hang check */
    const char *amiberry;
    int visible, log_on;
    int date_from_host;         /* the clock by DATE (the a500 template) */
    pid_t parent;
    double t0;                  /* the start, for snapshot.log */
    /* the crash check (amiga_emulation.h) */
    enum { CRASH_OFF, CRASH_RECORD, CRASH_ON } crash_mode;
    unsigned crash_grace;
    int end_on_alert;
    int armed;                  /* the exception mask is set in this Amiberry */
    int resume_pending;         /* paused for the arming, RESUME not answered yet */
    int mask_set;               /* the exception mask answered OK (arming) */
    int job_pending;            /* SNAP:job.script is written once armed */
    int job_started;            /* the job runs: its stops and alerts count */
    int have_base;              /* alert_base holds the words at the job's start */
    unsigned long execbase;     /* exec's base at the job's start */
    struct amiga_emulation_alert_words alert_base;
    double next_crash_poll;
    double crash_end;           /* the end of the grace after the crash */
    unsigned stops;             /* stops let go on */
    int told_recoverable, told_status;  /* snapshot.log lines said once */
    int stop_tries;             /* polls that asked about the current stop */
    int disarmed;               /* the mask cleared after the first crash */
    struct crash_record crash;
    char *cold_job;             /* TEST:run.script of a session without SNAP: */
    /* amiga_emulation_get_stats */
    double slot_from, slot_got, end_at;
    enum amiga_emulation_snapshot_use snap_use;
    char *machine;
};

/* ------------------------------------------------------------- helpers */

static double now(void)
{
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec / 1e9;
}

static void sleep_ms(long ms)
{
    struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };

    nanosleep(&ts, NULL);
}

static char *str_printf(const char *fmt, ...)
{
    va_list ap;
    int n;
    char *s;

    va_start(ap, fmt);
    n = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (n < 0 || !(s = malloc((size_t)n + 1)))
        return NULL;
    va_start(ap, fmt);
    vsnprintf(s, (size_t)n + 1, fmt, ap);
    va_end(ap);
    return s;
}

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    vsnprintf(err, errlen, fmt, ap);
    va_end(ap);
}

/* growing string */
struct sb {
    char *p;
    size_t n, cap;
    int bad;
};

static void sb_add(struct sb *b, const char *s, size_t n)
{
    if (b->bad)
        return;
    if (b->n + n + 1 > b->cap) {
        size_t cap = b->cap ? b->cap : 4096;
        char *p;

        while (cap < b->n + n + 1)
            cap *= 2;
        if (!(p = realloc(b->p, cap))) {
            b->bad = 1;
            return;
        }
        b->p = p;
        b->cap = cap;
    }
    memcpy(b->p + b->n, s, n);
    b->n += n;
    b->p[b->n] = 0;
}

static void sb_str(struct sb *b, const char *s)
{
    sb_add(b, s, strlen(s));
}

/* s (n bytes) with @EMULATION_DIR@ replaced */
static void sb_subst(struct sb *b, const char *s, size_t n, const char *emulation_dir)
{
    static const char ph[] = "@EMULATION_DIR@";
    const size_t phn = sizeof ph - 1;
    size_t i = 0, start = 0;

    while (i + phn <= n) {
        if (!memcmp(s + i, ph, phn)) {
            sb_add(b, s + start, i - start);
            sb_str(b, emulation_dir);
            i += phn;
            start = i;
        } else {
            i++;
        }
    }
    sb_add(b, s + start, n - start);
}

static int has_char(const char *s, const char *chars)
{
    return strpbrk(s, chars) != NULL;
}

/* an environment switch: set, not empty and not "0" */
static int env_on(const char *name)
{
    const char *v = getenv(name);

    return v && *v && strcmp(v, "0");
}

/* $AMIGA_EMULATION_COVERAGE: where the session's coverage files go (NULL:
   no coverage) */
static const char *coverage_dir(void)
{
    const char *v = getenv("AMIGA_EMULATION_COVERAGE");

    return v && *v ? v : NULL;
}

static int file_exists(const char *path)
{
    return access(path, F_OK) == 0;
}

/* whether path begins as a savestate of Amiberry (an IFF-like file: the
   chunk "ASF " first) */
static int is_savestate(const char *path)
{
    unsigned char head[4];
    FILE *f = fopen(path, "rb");
    int ok = f && fread(head, 1, 4, f) == 4 && !memcmp(head, "ASF ", 4);

    if (f)
        fclose(f);
    return ok;
}

static int rm_entry(const char *path, const struct stat *st, int flag, struct FTW *ftw)
{
    (void)st; (void)flag; (void)ftw;
    remove(path);
    return 0;
}

static void rm_tree(const char *dir)
{
    if (dir)
        nftw(dir, rm_entry, 16, FTW_DEPTH | FTW_PHYS);
}

static int mkdirs(const char *base, const char *const *subs)
{
    for (; *subs; subs++) {
        char *d = str_printf("%s/%s", base, *subs);
        int r = d ? mkdir(d, 0700) : -1;

        if (r && errno != EEXIST) {
            free(d);
            return -1;
        }
        free(d);
    }
    return 0;
}

static int write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");

    if (!f)
        return -1;
    if (fputs(text, f) == EOF) {
        fclose(f);
        return -1;
    }
    return fclose(f) ? -1 : 0;
}

/* the value of `key=` in the configuration (malloc'd), NULL if missing */
static char *config_value(const char *cfg, const char *key)
{
    size_t kn = strlen(key);
    const char *p = cfg;

    while (*p) {
        const char *e = strchr(p, '\n');
        size_t n = e ? (size_t)(e - p) : strlen(p);

        if (n > kn && !strncmp(p, key, kn) && p[kn] == '=') {
            char *v = malloc(n - kn);

            if (v) {
                memcpy(v, p + kn + 1, n - kn - 1);
                v[n - kn - 1] = 0;
            }
            return v;
        }
        p += n + (e != NULL);
    }
    return NULL;
}

/* ------------------------------------------------------ configuration */

/* whether one of the n changes has the key key[0..len) */
static int has_key(const struct amiga_emulation_option *ch, size_t n, const char *key, size_t len)
{
    size_t i;

    for (i = 0; i < n; i++)
        if (strlen(ch[i].key) == len && !strncmp(key, ch[i].key, len))
            return 1;
    return 0;
}

/* the test's parameters with the changes of $AMIGA_EMULATION_CHANGES
   (amiga_emulation.h), which replace the test's of the same key: q is p
   with the merged changes, *own what to free (NULL without them); -1
   with a message in err on a bad entry */
static int env_changes(const struct amiga_emulation_params *p, struct amiga_emulation_params *q,
                       struct amiga_emulation_option **own, char **text, char *err, size_t errlen)
{
    const char *env = getenv("AMIGA_EMULATION_CHANGES");
    struct amiga_emulation_option *o;
    size_t i, k = 0, nenv, max = 1;
    char *s, *next;

    *q = *p;
    *own = NULL;
    *text = NULL;
    if (!env || !*env)
        return 0;
    for (s = (char *)env; *s; s++)
        max += *s == ';';
    if (!(*text = strdup(env)) || !(o = malloc((p->nchanges + max) * sizeof *o))) {
        free(*text);
        *text = NULL;
        set_err(err, errlen, "out of memory");
        return -1;
    }
    for (s = *text; s; s = next) {
        char *eq;

        if ((next = strchr(s, ';')))
            *next++ = 0;
        if (!*s)
            continue;
        if ((eq = strchr(s, '=')))
            *eq++ = 0;
        if (!*s || has_char(s, "\n") || (eq && has_char(eq, "\n"))) {
            set_err(err, errlen, "bad entry \"%s\" in AMIGA_EMULATION_CHANGES", s);
            free(o);
            free(*text);
            *text = NULL;
            return -1;
        }
        o[k].key = s;
        o[k++].value = eq;
    }
    nenv = k;
    for (i = 0; i < p->nchanges; i++)
        if (!has_key(o, nenv, p->changes[i].key, strlen(p->changes[i].key)))
            o[k++] = p->changes[i];
    q->changes = o;
    q->nchanges = k;
    *own = o;
    return 0;
}

static char *config_text(const struct amiga_emulation_params *p, const char *emulation_dir,
                         const char *test_dir, char *err, size_t errlen);

char *amiga_emulation_config(const struct amiga_emulation_params *p, const char *emulation_dir,
                             const char *test_dir, char *err, size_t errlen)
{
    struct amiga_emulation_params q;
    struct amiga_emulation_option *own;
    char *text, *cfg;

    if (env_changes(p, &q, &own, &text, err, errlen))
        return NULL;
    cfg = config_text(&q, emulation_dir, test_dir, err, errlen);
    free(own);
    free(text);
    return cfg;
}

static char *config_text(const struct amiga_emulation_params *p, const char *emulation_dir,
                         const char *test_dir, char *err, size_t errlen)
{
    struct sb b = { 0 };
    const struct machine *m = find_machine(p->machine);
    const char *line;
    size_t i;

    if (!m) {
        set_err(err, errlen, "unknown machine \"%s\"", p->machine);
        return NULL;
    }
    line = m->template_text;
    if (has_char(test_dir, ",\n") || has_char(emulation_dir, ",\n")) {
        set_err(err, errlen, "directories must not contain commas or newlines");
        return NULL;
    }
    for (i = 0; i < p->nmounts; i++)
        if (!p->mounts[i].volume || !*p->mounts[i].volume || has_char(p->mounts[i].volume, ":,\n")
            || !p->mounts[i].host_dir || has_char(p->mounts[i].host_dir, ",\n")
            || !strcmp(p->mounts[i].volume, "TEST")) {
            set_err(err, errlen, "bad mount %zu (volume without colon/comma, not TEST; directory without comma)", i);
            return NULL;
        }

    /* the template without the lines of changed keys */
    while (*line) {
        const char *end = strchr(line, '\n');
        size_t n = end ? (size_t)(end - line) : strlen(line);
        const char *eq = memchr(line, '=', n);
        int skip = 0;

        if (eq && *line != ';')
            skip = has_key(p->changes, p->nchanges, line, (size_t)(eq - line))
                   || has_key(m->changes, m->nchanges, line, (size_t)(eq - line));
        if (!skip) {
            sb_subst(&b, line, n, emulation_dir);
            sb_str(&b, "\n");
        }
        line += n + (end != NULL);
    }
    /* the machine's changes, unless the test changes the key itself */
    for (i = 0; i < m->nchanges; i++)
        if (!has_key(p->changes, p->nchanges, m->changes[i].key, strlen(m->changes[i].key))) {
            sb_str(&b, m->changes[i].key);
            sb_str(&b, "=");
            sb_subst(&b, m->changes[i].value, strlen(m->changes[i].value), emulation_dir);
            sb_str(&b, "\n");
        }
    /* changed values */
    for (i = 0; i < p->nchanges; i++) {
        if (!p->changes[i].value)
            continue;
        if (has_char(p->changes[i].key, "=\n") || has_char(p->changes[i].value, "\n")) {
            set_err(err, errlen, "bad change \"%s\"", p->changes[i].key);
            free(b.p);
            return NULL;
        }
        sb_str(&b, p->changes[i].key);
        sb_str(&b, "=");
        sb_subst(&b, p->changes[i].value, strlen(p->changes[i].value), emulation_dir);
        sb_str(&b, "\n");
    }
    /* TEST: (DH1) and the extra mounts (DH2...); DH0 is the hardfile */
    for (i = 0; i <= p->nmounts; i++) {
        const char *vol = i ? p->mounts[i - 1].volume : "TEST";
        const char *dir = i ? p->mounts[i - 1].host_dir : test_dir;
        const char *rw = !i || p->mounts[i - 1].writable ? "rw" : "ro";
        char *l = str_printf("filesystem2=%s,DH%zu:%s:%s,0\nuaehf%zu=dir,%s,DH%zu:%s:%s,0\n",
                             rw, i + 1, vol, dir, i + 1, rw, i + 1, vol, dir);

        if (!l) {
            b.bad = 1;
            break;
        }
        sb_str(&b, l);
        free(l);
    }
    if (b.bad) {
        set_err(err, errlen, "out of memory");
        free(b.p);
        return NULL;
    }
    return b.p;
}

/* the test's script with FailAt in front and run.done behind it; with
   started, TEST:run.started first (the job's start for the crash check in
   a session without SNAP:, whose own mark is SNAP:started) */
static char *script_text(const char *script, int started)
{
    size_t n = script ? strlen(script) : 0;

    return str_printf("; generated by amiga_emulation - TEST:%s marks the end\n"
                      "%sFailAt 1000\n%s%s"
                      "Echo >TEST:%s \"done\"\n",
                      DONE_FILE, started ? "Echo >TEST:" STARTED_FILE " \"\"\n" : "",
                      script ? script : "", n && script[n - 1] != '\n' ? "\n" : "", DONE_FILE);
}

char *amiga_emulation_script(const char *script)
{
    return script_text(script, 1);
}

const char *amiga_emulation_status_name(enum amiga_emulation_status s)
{
    switch (s) {
    case AMIGA_EMULATION_DONE: return "done";
    case AMIGA_EMULATION_TIMEOUT: return "timeout";
    case AMIGA_EMULATION_HALT: return "halt";
    case AMIGA_EMULATION_EXITED: return "exited early";
    case AMIGA_EMULATION_CRASH: return "crash";
    default: return "failed";
    }
}

int amiga_emulation_cpu_halted(const char *before, const char *after)
{
    const char *sr;

    if (!before || !after || strncmp(after, "OK\t", 3) || strcmp(before, after)
        || !(sr = strstr(after, "\tSR=")))
        return 0;
    sr += 4;
    /* four hex digits, the field ends there */
    if (strspn(sr, "0123456789abcdefABCDEF") != 4 || (sr[4] && sr[4] != '\t'))
        return 0;
    return (strtoul((char[]){ sr[0], sr[1], sr[2], sr[3], 0 }, NULL, 16) >> 8 & 7) == 7;
}

/* the signature of a directory tree (the hang check): a sum over every
   entry of a hash of its path, kind, size and modification time, so a
   file that is created, removed, written to or touched changes it.  The
   sum does not depend on the order the directory lists its entries in. */
static unsigned long long tree_sum;
static size_t tree_entries;

static unsigned long long fnv_mix(unsigned long long h, const void *p, size_t n)
{
    const unsigned char *b = p;

    while (n--) {
        h ^= *b++;
        h *= 1099511628211ULL;
    }
    return h;
}

static int tree_entry(const char *path, const struct stat *st, int flag, struct FTW *ftw)
{
    unsigned long long h = 1469598103934665603ULL;
    long long v[4] = { (long long)(st->st_mode & S_IFMT), (long long)st->st_size,
                       (long long)st->st_mtim.tv_sec, (long long)st->st_mtim.tv_nsec };

    (void)flag; (void)ftw;
    h = fnv_mix(h, path, strlen(path));
    h = fnv_mix(h, v, sizeof v);
    tree_sum += h;
    tree_entries++;
    return tree_entries >= 100000 ? 1 : 0;      /* a tree this large is not a test's */
}

int amiga_emulation_tree_signature(const char *dir, unsigned long long *sig)
{
    int r;

    tree_sum = 0;
    tree_entries = 0;
    r = nftw(dir, tree_entry, 16, FTW_PHYS);
    if (r < 0 || !tree_entries)
        return -1;
    *sig = tree_sum;
    return 0;
}

int amiga_emulation_quiet_check(struct amiga_emulation_quiet *q, unsigned long long sig,
                                double at, double after)
{
    if (!q->started || q->sig != sig) {
        q->started = 1;
        q->sig = sig;
        q->since = at;
        return 0;
    }
    return after > 0 && at - q->since >= after;
}

/* ----------------------------------------------------------------- run */

/* the files the configuration needs: Kickstart ROM and hardfile */
int amiga_emulation_check_rom(const char *rom, char *err, size_t errlen)
{
    static const char magic[] = "AMIROMTYPE1";
    char head[sizeof magic - 1], *real, *slash, *key;
    FILE *f = fopen(rom, "rb");
    int encrypted, r = 0;

    if (!f) {
        set_err(err, errlen, "Kickstart ROM %s missing (see AMIGA-EMULATION-SETUP.md)", rom);
        return -1;
    }
    encrypted = fread(head, 1, sizeof head, f) == sizeof head && !memcmp(head, magic, sizeof head);
    fclose(f);
    if (!encrypted)
        return 0;
    /* Amiberry looks for rom.key in the directory of the ROM's real path */
    real = realpath(rom, NULL);
    slash = real ? strrchr(real, '/') : NULL;
    key = slash ? str_printf("%.*s/rom.key", (int)(slash - real), real) : NULL;
    if (!key || !file_exists(key)) {
        set_err(err, errlen, "Kickstart ROM %s is encrypted (Cloanto), rom.key missing beside %s "
                "(see AMIGA-EMULATION-SETUP.md)", rom, real ? real : rom);
        r = -1;
    }
    free(key);
    free(real);
    return r;
}

static int check_files(const char *cfg, char *err, size_t errlen)
{
    char *rom = config_value(cfg, "kickstart_rom_file");
    char *hdf = config_value(cfg, "hardfile2");
    char *path = NULL;
    int bad = 0;

    if (rom && *rom && amiga_emulation_check_rom(rom, err, errlen)) {
        bad = 1;
    } else if (hdf) {
        char *p = strstr(hdf, "DH0:"), *c;

        if (p && (c = strchr(p + 4, ',')) != NULL) {
            path = strndup(p + 4, (size_t)(c - p - 4));
            if (path && !file_exists(path)) {
                set_err(err, errlen, "hardfile %s missing (see AMIGA-EMULATION-SETUP.md)", path);
                bad = 1;
            }
        }
    }
    free(rom);
    free(hdf);
    free(path);
    return bad ? -1 : 0;
}

/* XDG_RUNTIME_DIR: short, the socket path must fit into sun_path */
static char *make_runtime_dir(void)
{
    struct sockaddr_un sa;
    const char *tmp = getenv("TMPDIR");
    char *d;

    if (!tmp || strlen(tmp) + 40 > sizeof sa.sun_path)
        tmp = "/tmp";
    d = str_printf("%s/amiemu-XXXXXX", tmp);
    if (d && !mkdtemp(d)) {
        free(d);
        d = NULL;
    }
    return d;
}

/* A mount namespace of its own for this process, with the same user and
   without root (a user namespace that maps only the own ids); 0 = done.
   Fails where the system does not allow it. */
static int own_mounts(void)
{
#ifdef __linux__
    static const char *const files[] = { "setgroups", "uid_map", "gid_map" };
    unsigned id[] = { 0, (unsigned)getuid(), (unsigned)getgid() };
    char path[32], text[32];
    size_t i;

    if (syscall(SYS_unshare, CLONE_NEWUSER | CLONE_NEWNS))
        return -1;
    for (i = 0; i < 3; i++) {
        int fd, n, bad;

        snprintf(path, sizeof path, "/proc/self/%s", files[i]);
        n = i ? snprintf(text, sizeof text, "%u %u 1", id[i], id[i])
              : snprintf(text, sizeof text, "deny");
        fd = open(path, O_WRONLY);
        if (fd < 0)
            return -1;
        bad = write(fd, text, (size_t)n) != n;
        close(fd);
        if (bad)
            return -1;
    }
    return mount(NULL, "/", NULL, MS_REC | MS_PRIVATE, NULL) ? -1 : 0;
#else
    return -1;
#endif
}

/* 1 if a child can have its own mounts and bind dir */
static int can_bind(const char *dir)
{
    int st;
    pid_t pid = fork();

    if (pid == 0) {
#ifdef __linux__
        _exit(own_mounts() || mount(dir, dir, NULL, MS_BIND | MS_REC, NULL) ? 1 : 0);
#else
        (void)dir;
        _exit(1);
#endif
    }
    if (pid < 0)
        return 0;
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return 0;
    return WIFEXITED(st) && !WEXITSTATUS(st);
}

static int snap_bind(const struct amiga_emulation *e);

static void child(const struct amiga_emulation *e, const char *work_dir, const char *runtime_dir, const char *home_dir,
                  const char *amiberry, int visible, int log_on, const char *statefile,
                  pid_t parent)
{
    static const char *const xdg[][2] = {
        { "XDG_CONFIG_HOME", "xdg/config" }, { "XDG_DATA_HOME", "xdg/data" },
        { "XDG_STATE_HOME", "xdg/state" }, { "XDG_CACHE_HOME", "xdg/cache" },
    };
    size_t i;
    int log;

    setpgid(0, 0);
    /* before PR_SET_PDEATHSIG, which a change of the credentials may clear */
    if (snap_bind(e))
        _exit(126);
#ifdef __linux__
    /* the emulator dies with the process that started it (a crashed or
       killed runner would leave it running in its own group) */
    if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != parent)
        _exit(126);
#endif
    if (chdir(work_dir))
        _exit(126);
    /* the supervisor ignores SIGPIPE; Amiberry gets the default */
    signal(SIGPIPE, SIG_DFL);
    /* appended: a session can start Amiberry twice (snapshot mode) */
    log = open("amiberry.log", O_WRONLY | O_CREAT | O_APPEND, 0644);
    if (log >= 0) {
        dup2(log, 1);
        dup2(log, 2);
        close(log);
    }
    for (i = 0; i < sizeof xdg / sizeof xdg[0]; i++) {
        char *v = str_printf("%s/%s", work_dir, xdg[i][1]);

        if (v)
            setenv(xdg[i][0], v, 1);
    }
    setenv("XDG_RUNTIME_DIR", runtime_dir, 1);
    setenv("AMIBERRY_HOME_DIR", home_dir, 1);
    if (!visible) {
        unsetenv("DISPLAY");
        unsetenv("WAYLAND_DISPLAY");
        unsetenv("XDG_ACTIVATION_TOKEN");
        unsetenv("DESKTOP_STARTUP_ID");
        setenv("SDL_VIDEO_DRIVER", "offscreen", 1);
        setenv("SDL_AUDIO_DRIVER", "dummy", 1);
    }
    {
        const char *argv[8];
        int n = 0;

        argv[n++] = amiberry;
        argv[n++] = "--config";
        argv[n++] = "amiberry.uae";
        argv[n++] = "-G";
        if (log_on)
            argv[n++] = "--log";
        if (statefile) {
            argv[n++] = "--statefile";
            argv[n++] = statefile;
        }
        argv[n] = NULL;
        execvp(amiberry, (char *const *)argv);
    }
    _exit(127);
}

unsigned amiga_emulation_slots_for_cpus(long cpus)
{
    long n;

    if (cpus < 1)
        return 1;
    if (cpus > 1000000)
        cpus = 1000000;
    n = (6 * cpus + 5) / 10;
    if (n < 1)
        n = 1;
    if (n > (long)AMIGA_EMULATION_SLOTS_LIMIT)
        n = (long)AMIGA_EMULATION_SLOTS_LIMIT;
    return (unsigned)n;
}

static unsigned slots_default(void)
{
    return amiga_emulation_slots_for_cpus(sysconf(_SC_NPROCESSORS_ONLN));
}

unsigned amiga_emulation_slot_max(const char *dir)
{
    const char *env = getenv("AMIGA_EMULATION_MAX");
    char *path, buf[32], *p, *e;
    unsigned long n;
    size_t len = 0;
    FILE *f;

    if (env && *env)
        return (unsigned)strtoul(env, NULL, 10);
    path = str_printf("%s/max", dir);
    f = path ? fopen(path, "r") : NULL;
    free(path);
    if (f) {
        len = fread(buf, 1, sizeof buf - 1, f);
        /* more than a number fits: not a number of slots */
        if (fgetc(f) != EOF)
            len = 0;
        fclose(f);
    }
    buf[len] = 0;
    for (p = buf; *p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'; p++)
        ;
    if (*p < '0' || *p > '9')
        return slots_default();
    errno = 0;
    n = strtoul(p, &e, 10);
    while (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')
        e++;
    if (errno || *e || !n || n > AMIGA_EMULATION_SLOTS_LIMIT)
        return slots_default();
    return (unsigned)n;
}

static int slot_take(const char *dir, unsigned max, int wait, int *index)
{
    unsigned k, m;

    *index = -1;
    if (!max)
        return open("/dev/null", O_RDONLY | O_CLOEXEC);
    if (mkdir(dir, 0700) && errno != EEXIST)
        return -1;
    for (;;) {
        /* the limit of the slot directory: read again on every try, so a
           change also counts for a waiting run */
        m = max == AMIGA_EMULATION_SLOTS_AUTO ? amiga_emulation_slot_max(dir) : max;
        if (!m)
            return open("/dev/null", O_RDONLY | O_CLOEXEC);
        for (k = 0; k < m; k++) {
            char *path = str_printf("%s/slot-%u.lock", dir, k);
            int fd = path ? open(path, O_RDWR | O_CREAT | O_CLOEXEC, 0600) : -1;

            free(path);
            if (fd < 0)
                return -1;
            if (!flock(fd, LOCK_EX | LOCK_NB)) {
                *index = (int)k;
                return fd;
            }
            close(fd);
        }
        if (!wait) {
            errno = EAGAIN;
            return -1;
        }
        sleep_ms(250);
    }
}

int amiga_emulation_slot(const char *dir, unsigned max, int wait)
{
    int index;

    return slot_take(dir, max, wait, &index);
}

/* snapshot mode unless AMIGA_EMULATION_SNAPSHOT is 0 */
static int snapshot_wanted(void)
{
    const char *v = getenv("AMIGA_EMULATION_SNAPSHOT");

    return !v || strcmp(v, "0");
}

/* the runs of this process that are started and not freed yet */
static unsigned active_runs;

/* the last amiga_emulation_start failed only because no slot was free */
static int no_slot;

int amiga_emulation_no_slot(void)
{
    return no_slot;
}

static char *slots_dir(void)
{
    const char *xdg = getenv("XDG_RUNTIME_DIR");

    return xdg && *xdg ? str_printf("%s/amiga-emulation-slots", xdg)
                       : str_printf("/tmp/amiga-emulation-slots-%u", (unsigned)getuid());
}

/* AMIBERRY_HOME_DIR of every session: amiberry-home beside the slots,
   made once and kept.  Without it Amiberry's home is ~/Amiberry, whose
   ROMs directory it scans (CRC32 and SHA-1 of every file) at every start;
   in this directory it finds only what it puts there itself on its first
   start (its AROS ROMs, empty folders).  The sessions name their ROM and
   media in the configuration, so they need nothing of the user's home. */
static char *amiberry_home(void)
{
    char *dir = slots_dir(), *home = dir ? str_printf("%s/amiberry-home", dir) : NULL;

    if (home && ((mkdir(dir, 0700) && errno != EEXIST) || (mkdir(home, 0700) && errno != EEXIST))) {
        free(home);
        home = NULL;
    }
    free(dir);
    return home;
}

/* a slot for this run: $AMIGA_EMULATION_MAX of them, else the number in
   the slot directory's file max, else 4 (amiga_emulation_slot_max).  The
   limit is hard: every session holds a slot.  Only a process without a
   run of its own waits: one that already runs sessions (a runner with
   parallel > 1) takes a free slot if there is one, else the start fails
   with no_slot: the runner tries again every AMIGA_EMULATION_SLOT_RETRY_MS
   and collects meanwhile its sessions that have ended (amiga_emulation.h).
   *index: the slot's number, -1 without a
   limit (AMIGA_EMULATION_MAX=0); *lock: the path of its lock file (NULL
   without a slot number, or out of memory) */
static int take_slot(int *index, char **lock, char *err, size_t errlen)
{
    char *dir = slots_dir();
    int fd = dir ? slot_take(dir, AMIGA_EMULATION_SLOTS_AUTO, active_runs == 0, index) : -1;

    *lock = fd >= 0 && *index >= 0 ? str_printf("%s/slot-%d.lock", dir, *index) : NULL;
    if (fd < 0 && active_runs && errno == EAGAIN) {
        no_slot = 1;
        set_err(err, errlen, "no free emulator slot in %s (sessions of this process running: %u)",
                dir, active_runs);
    } else if (fd < 0) {
        set_err(err, errlen, "cannot take an emulator slot in %s: %s", dir ? dir : "",
                strerror(errno));
    }
    free(dir);
    return fd;
}

static int command_wait(struct amiga_emulation *e, const char *const *args, char *reply,
                        size_t len, double wait);
static int start_supervisor(struct amiga_emulation *e, const char *statefile, char *err,
                            size_t errlen);

static long long to_us(double t)
{
    return (long long)(t * 1e6);
}

static double from_us(long long us)
{
    return us / 1e6;
}

/* starts Amiberry (in the supervisor).  The time limit counts from here:
   the job is in place before (TEST:run.script for a cold boot,
   SNAP:job.script for a restore); a first-save session's cold boot until
   the save has a limit of the same length from its own start. */
static int launch(struct amiga_emulation *e, const char *statefile, char *err, size_t errlen)
{
    /* a second start of the session: not the ended one's socket */
    unlink(e->socket_path);
    e->exited = 0;
    e->deadline = now() + e->timeout;
    e->cpu_regs[0] = 0;
    e->cpu_halted = 0;
    memset(&e->quiet, 0, sizeof e->quiet);
    e->hung = 0;
    e->next_quiet = 0;
    e->next_cpu_poll = now() + CPU_POLL;
    /* the crash check: armed anew in this Amiberry; the job starts anew */
    e->armed = 0;
    e->disarmed = 0;
    e->resume_pending = 0;
    e->mask_set = 0;
    e->job_started = 0;
    e->have_base = 0;
    e->next_crash_poll = now() + CPU_POLL;
    e->pid = fork();
    if (e->pid < 0) {
        set_err(err, errlen, "fork: %s", strerror(errno));
        return -1;
    }
    if (e->pid == 0)
        child(e, e->work_dir, e->runtime_dir, e->home_dir, e->amiberry, e->visible, e->log_on,
              statefile, e->parent);
    setpgid(e->pid, e->pid);
    if (e->sh) {
        atomic_store(&e->sh->pgid, (int)e->pid);
        atomic_store(&e->sh->launched, to_us(e->deadline - e->timeout));
    }
    return 0;
}

static void set_use(struct amiga_emulation *e, enum amiga_emulation_snapshot_use u)
{
    e->snap_use = u;
    if (e->sh)
        atomic_store(&e->sh->snap_use, (int)u);
}

/* ------------------------------------------------------- snapshot mode */

#define SNAP_VOLUME         "SNAP"
#define SNAP_READY          "ready"
#define SNAP_STARTED        "started"
#define SNAP_TESTCHECK      ".snapcheck"    /* on TEST:, for a moment */
#define SNAP_JOB            "job.script"
#define SNAP_WAITER         "waitjob"
#define SNAP_LOG            "snapshot.log"  /* in the work directory */
#define SNAP_SAVE_DELAY     0.5     /* seconds between SNAP:ready and SAVESTATE */
#define SNAP_RESTORE_GRACE  15      /* seconds from the start to SNAP:started (a
                                       restore takes about 1 s, much longer
                                       on a busy host); the tests of the
                                       library set a shorter one with
                                       AMIGA_EMULATION_SNAP_RESTORE_GRACE */
#define SNAP_NO_START       ".nostart"      /* beside a kept snapshot whose
                                               restore got no start */
/* The version of how a state is made, in every key: count it up when a
   change here makes the states saved before unfit for a restore and the
   key does not see it otherwise (the configuration, the prologue, the
   waiter and the media are in the key already), e.g. a change of the
   moment of the save or of what the slot's directories hold then.
   3: Amiberry runs with AMIBERRY_HOME_DIR (amiberry_home), not with the
   user's ~/Amiberry: the states saved before are not restored.
   4: the boot that saves checks Amiberry's version. */
#define SNAP_FORMAT         4

/* TEST:run.script of every session in snapshot mode (AmigaDOS 1.3 syntax:
   it also runs under Kickstart 1.3); the state is saved in the waiter */
static const char snap_prologue[] =
    "FAILAT 1000\n"
    "ECHO >" SNAP_VOLUME ":" SNAP_READY " \"ready\"\n"
    SNAP_VOLUME ":" SNAP_WAITER "\n"
    "EXECUTE " SNAP_VOLUME ":" SNAP_JOB "\n";

/* SNAP:waitjob (waitjob.s, assembled by vasm in the build) */
static constexpr unsigned char snap_waiter[] = {
#embed "waitjob"
};

/* its start: the hunk header of one hunk and the code hunk's type */
struct hunk_start {
    unsigned char type0, type1, type2, type3;       /* HUNK_HEADER */
    unsigned char res0, res1, res2, res3;           /* no resident libraries */
    unsigned char num0, num1, num2, num3;           /* hunks */
    unsigned char first0, first1, first2, first3;
    unsigned char last0, last1, last2, last3;
    unsigned char size0, size1, size2, size3;       /* of hunk 0 in longs */
    unsigned char code0, code1, code2, code3;       /* HUNK_CODE */
};
static constexpr struct hunk_start snap_waiter_start = {
#embed "waitjob" limit(28)
};
#define SNAP_BE32(f) ((unsigned long)snap_waiter_start.f##0 << 24 | (unsigned long)snap_waiter_start.f##1 << 16 \
                      | (unsigned long)snap_waiter_start.f##2 << 8 | snap_waiter_start.f##3)
static_assert(SNAP_BE32(type) == 0x3f3, "waitjob: no HUNK_HEADER (not an AmigaDOS executable)");
static_assert(SNAP_BE32(res) == 0 && SNAP_BE32(num) == 1 && SNAP_BE32(first) == 0
              && SNAP_BE32(last) == 0, "waitjob: not exactly one hunk");
static_assert(SNAP_BE32(code) == 0x3e9, "waitjob: the hunk is not HUNK_CODE");
static_assert(SNAP_BE32(size) > 0 && sizeof snap_waiter == 32 + 4 * SNAP_BE32(size) + 4,
              "waitjob: not one code hunk with HUNK_END only (size, relocations, symbols)");

static unsigned long long fnv(unsigned long long h, const void *p, size_t n)
{
    const unsigned char *s = p;

    while (n--) {
        h ^= *s++;
        h *= 0x100000001b3ULL;
    }
    return h;
}

/* the identity of a file into the hash: its real path, device, inode,
   size and modification time (not its content: a hash of the hardfiles,
   64 MB each, would cost every session more than a restore takes; a
   change through the file system changes the time, a copy the inode) */
static unsigned long long fnv_file(unsigned long long h, const char *path)
{
    struct stat st;
    char *real;

    if (path && !stat(path, &st)) {
        long long v[5] = { (long long)st.st_dev, (long long)st.st_ino, (long long)st.st_size,
                           (long long)st.st_mtim.tv_sec, (long long)st.st_mtim.tv_nsec };

        real = realpath(path, NULL);
        if (real)
            h = fnv(h, real, strlen(real) + 1);
        free(real);
        return fnv(h, v, sizeof v);
    }
    return fnv(h, "?", 1);
}

/* the identity of rom.key beside the Kickstart ROM's real path (Amiberry
   decrypts an encrypted ROM with it, amiga_emulation_check_rom) */
static unsigned long long fnv_rom_key(unsigned long long h, const char *cfg)
{
    char *rom = config_value(cfg, "kickstart_rom_file");
    char *real = rom && *rom ? realpath(rom, NULL) : NULL;
    char *slash = real ? strrchr(real, '/') : NULL;
    char *key = slash ? str_printf("%.*s/rom.key", (int)(slash - real), real) : NULL;

    h = fnv_file(h, key);
    free(key);
    free(real);
    free(rom);
    return h;
}

/* the program's path as execvp finds it (malloc'd), NULL if not found */
static char *find_program(const char *name)
{
    const char *path = getenv("PATH"), *p;

    if (strchr(name, '/'))
        return strdup(name);
    for (p = path ? path : ""; *p;) {
        size_t n = strcspn(p, ":");
        char *f = str_printf("%.*s/%s", (int)n, p, name);

        if (f && !access(f, X_OK))
            return f;
        free(f);
        p += n + (p[n] == ':');
    }
    return NULL;
}

static int write_bytes(const char *path, const void *buf, size_t n)
{
    FILE *f = fopen(path, "wb");

    if (!f)
        return -1;
    if (fwrite(buf, 1, n, f) != n) {
        fclose(f);
        return -1;
    }
    return fclose(f) ? -1 : 0;
}

/* removes what path is: a link (not what it points to), a file, a tree */
static void remove_path(const char *path)
{
    struct stat st;

    if (lstat(path, &st))
        return;
    if (S_ISDIR(st.st_mode))
        rm_tree(path);
    else
        unlink(path);
}

/* path as an empty directory of its own (not a link) */
static int fresh_dir(const char *path)
{
    remove_path(path);
    return mkdir(path, 0700);
}

static char *slot_path(const char *slot_dir, const char *name, size_t i)
{
    return i == (size_t)-1 ? str_printf("%s/%s", slot_dir, name)
                           : str_printf("%s/%s-%zu", slot_dir, name, i);
}

/* the keys whose whole value is a medium the boot reads (empty: none) */
static const char *const media_keys[] = {
    "kickstart_rom_file", "kickstart_ext_rom_file", "cart_file", "flash_file",
    "floppy0", "floppy1", "floppy2", "floppy3",
    "cdimage0", "cdimage1", "cdimage2", "cdimage3",
};

/* the media of a configuration: the files of media_keys and the image of
   every hardfile2 line (ACCESS,DEVICE:PATH,...), in the order of the text;
   a NULL-terminated array of malloc'd paths, NULL without memory.  The
   directory mounts (filesystem2) are not media: they are the session's. */
static char **config_media(const char *cfg)
{
    char **v = calloc(1, sizeof *v);
    size_t n = 0;
    const char *p = cfg;

    while (v && *p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p), i;
        const char *eq = memchr(p, '=', len), *s = NULL, *c;
        size_t sn = 0;

        for (i = 0; eq && i < sizeof media_keys / sizeof media_keys[0]; i++)
            if ((size_t)(eq - p) == strlen(media_keys[i]) && !strncmp(p, media_keys[i], (size_t)(eq - p))) {
                s = eq + 1;
                sn = len - (size_t)(s - p);
                /* cdimageN=PATH,OPTIONS */
                if (!strncmp(p, "cdimage", 7) && (c = memchr(s, ',', sn)) != NULL)
                    sn = (size_t)(c - s);
            }
        if (eq && (size_t)(eq - p) == 9 && !strncmp(p, "hardfile2", 9)
            && (c = memchr(eq, ',', len - (size_t)(eq - p))) != NULL
            && (s = memchr(c, ':', len - (size_t)(c - p))) != NULL) {
            s++;
            sn = strcspn(s, ",\n");
        }
        if (s && sn) {
            char **nv = realloc(v, (n + 2) * sizeof *v);

            if (!nv || !(nv[n] = strndup(s, sn))) {
                v = nv ? nv : v;
                break;
            }
            v = nv;
            v[++n] = NULL;
        }
        p += len + (e != NULL);
    }
    if (v && *p) {
        /* out of memory */
        for (n = 0; v[n]; n++)
            free(v[n]);
        free(v);
        v = NULL;
    }
    return v;
}

static void free_media(char **v)
{
    size_t i;

    for (i = 0; v && v[i]; i++)
        free(v[i]);
    free(v);
}

/* cfg with every from replaced by to (cfg freed); NULL: out of memory */
static char *replace_all(char *cfg, const char *from, const char *to)
{
    struct sb b = { 0 };
    const char *s = cfg, *f;
    size_t n = strlen(from);

    if (!n)
        return cfg;
    while ((f = strstr(s, from)) != NULL) {
        sb_add(&b, s, (size_t)(f - s));
        sb_str(&b, to);
        s = f + n;
    }
    sb_str(&b, s);
    free(cfg);
    if (b.bad) {
        free(b.p);
        return NULL;
    }
    return b.p;
}

/* cfg without its comment lines (cfg freed); NULL: out of memory */
static char *drop_comments(char *cfg)
{
    struct sb b = { 0 };
    const char *s = cfg;

    while (*s) {
        const char *e = strchr(s, '\n');
        size_t n = e ? (size_t)(e - s) + 1 : strlen(s);

        if (*s != ';')
            sb_add(&b, s, n);
        s += n;
    }
    sb_str(&b, "");
    free(cfg);
    if (b.bad) {
        free(b.p);
        return NULL;
    }
    return b.p;
}

/* the media (ROM, hardfiles, ...) by their real paths, without the
   comments (they name the emulation directory): the same files reached
   through other links (amiga-emulation/ of another worktree) give the
   same configuration, so the same key (the state stores the real path of
   the hardfile anyway); the owner in the file name keeps the snapshots of
   different build directories apart */
static char *resolve_files(char *cfg)
{
    char **media, *real;
    size_t i;

    if (!(cfg = drop_comments(cfg)))
        return NULL;
    if (!(media = config_media(cfg))) {
        free(cfg);
        return NULL;
    }
    for (i = 0; media[i]; i++) {
        real = realpath(media[i], NULL);
        if (cfg && real && strcmp(real, media[i]) && !has_char(real, ",\n"))
            cfg = replace_all(cfg, media[i], real);
        free(real);
    }
    free_media(media);
    return cfg;
}

char *amiga_emulation_snapshot_config(const struct amiga_emulation_params *p,
                                      const char *emulation_dir, const char *slot_dir, char *err,
                                      size_t errlen)
{
    struct amiga_emulation_params q = *p;
    struct amiga_emulation_mount *m = calloc(p->nmounts + 1, sizeof *m);
    char **dirs = calloc(p->nmounts + 2, sizeof *dirs);
    char *cfg = NULL;
    size_t i;
    int bad = !m || !dirs;

    for (i = 0; !bad && i < p->nmounts; i++) {
        if (p->mounts[i].volume && !strcasecmp(p->mounts[i].volume, SNAP_VOLUME)) {
            set_err(err, errlen, "mount %zu is " SNAP_VOLUME ":, the snapshot mode's volume", i);
            goto out;
        }
        m[i] = p->mounts[i];
        m[i].host_dir = dirs[i] = slot_path(slot_dir, "mnt", i);
        bad = !dirs[i];
    }
    if (!bad) {
        m[i].volume = SNAP_VOLUME;
        m[i].host_dir = dirs[i] = slot_path(slot_dir, "ctl", (size_t)-1);
        m[i].writable = 1;
        dirs[i + 1] = slot_path(slot_dir, "test", (size_t)-1);
        bad = !dirs[i] || !dirs[i + 1];
    }
    if (bad) {
        set_err(err, errlen, "out of memory");
        goto out;
    }
    q.mounts = m;
    q.nmounts = p->nmounts + 1;
    cfg = amiga_emulation_config(&q, emulation_dir, dirs[p->nmounts + 1], err, errlen);
    if (cfg && !(cfg = resolve_files(cfg)))
        set_err(err, errlen, "out of memory");
out:
    for (i = 0; dirs && i < p->nmounts + 2; i++)
        free(dirs[i]);
    free(dirs);
    free(m);
    return cfg;
}

/* a string with its length (so that "ab","c" and "a","bc" differ) */
static unsigned long long fnv_str(unsigned long long h, const char *s)
{
    size_t n = s ? strlen(s) : (size_t)-1;

    h = fnv(h, &n, sizeof n);
    return s ? fnv(h, s, n) : h;
}

unsigned long long amiga_emulation_snapshot_key(const char *cfg, const char *slot_dir,
                                                const char *machine, const char *amiberry)
{
    unsigned long long h = 0xcbf29ce484222325ULL;
    char *prog = find_program(amiberry ? amiberry : "amiberry"), *slot, *norm, **media;
    size_t i;

    /* the slot's paths (TEST:, the mounts, SNAP:) do not matter: the same
       configuration has the same key in every slot */
    slot = slot_dir && *slot_dir ? str_printf("%s/", slot_dir) : NULL;
    norm = strdup(cfg);
    if (norm && slot)
        norm = replace_all(norm, slot, "@SLOT@/");
    media = config_media(cfg);
    h = fnv(h, &(unsigned){ SNAP_FORMAT }, sizeof(unsigned));
    h = fnv_str(h, machine ? machine : "a1200");
    h = fnv_str(h, norm ? norm : cfg);
    h = fnv(h, snap_prologue, sizeof snap_prologue);
    h = fnv(h, snap_waiter, sizeof snap_waiter);
    for (i = 0; media && media[i]; i++)
        h = fnv_file(h, media[i]);
    if (!media)
        h = fnv(h, "!", 1);
    h = fnv_rom_key(h, cfg);
    h = fnv_file(h, prog);
    free_media(media);
    free(norm);
    free(slot);
    free(prog);
    return h;
}

unsigned long long amiga_emulation_inputs_key(const struct amiga_emulation_params *p)
{
    /* any slot: its paths are normalised away */
    static const char slot[] = "/inputs-key-slot";
    const char *dir = p->emulation_dir ? p->emulation_dir : getenv("AMIGA_EMULATION_DIR");
    char err[400], *cfg;
    unsigned long long k;

    if (!dir || !*dir)
        dir = AMIGA_EMULATION_DIR_DEFAULT;
    if (!(cfg = amiga_emulation_snapshot_config(p, dir, slot, err, sizeof err)))
        return 0;
    k = amiga_emulation_snapshot_key(cfg, slot, p->machine, p->amiberry);
    free(cfg);
    return k;
}

unsigned long long amiga_emulation_snapshot_config_id(const struct amiga_emulation_params *p)
{
    unsigned long long h = 0xcbf29ce484222325ULL;
    struct amiga_emulation_params q;
    struct amiga_emulation_option *own;
    char *text, err[1];
    size_t i;

    /* with $AMIGA_EMULATION_CHANGES: a state of its own (a bad one fails
       in amiga_emulation_config) */
    if (!env_changes(p, &q, &own, &text, err, sizeof err))
        p = &q;

    h = fnv_str(h, p->machine ? p->machine : "a1200");
    h = fnv(h, &p->nchanges, sizeof p->nchanges);
    for (i = 0; i < p->nchanges; i++)
        h = fnv_str(fnv_str(h, p->changes[i].key), p->changes[i].value);
    h = fnv(h, &p->nmounts, sizeof p->nmounts);
    for (i = 0; i < p->nmounts; i++) {
        h = fnv_str(h, p->mounts[i].volume);
        h = fnv(h, p->mounts[i].writable ? "w" : "r", 1);
    }
    free(own);
    free(text);
    return h;
}

struct snap_entry {
    char *path;
    struct timespec mtime;
};

static int snap_newer(const void *a, const void *b)
{
    const struct snap_entry *x = a, *y = b;

    if (x->mtime.tv_sec != y->mtime.tv_sec)
        return x->mtime.tv_sec > y->mtime.tv_sec ? -1 : 1;
    if (x->mtime.tv_nsec != y->mtime.tv_nsec)
        return x->mtime.tv_nsec > y->mtime.tv_nsec ? -1 : 1;
    return strcmp(x->path, y->path);
}

static int has_affixes(const char *name, const char *prefix, const char *suffix)
{
    size_t n = strlen(name), pn = strlen(prefix), sn = strlen(suffix);

    return n > pn + sn && !strncmp(name, prefix, pn) && !strcmp(name + n - sn, suffix);
}

int amiga_emulation_snapshot_prune(const char *slot_dir, unsigned keep)
{
    DIR *d = opendir(slot_dir);
    struct dirent *de;
    struct snap_entry *v = NULL;
    size_t n = 0, cap = 0, i;
    int removed = 0;

    if (!d)
        return -1;
    while ((de = readdir(d)) != NULL) {
        char *path;
        struct stat st;

        if (has_affixes(de->d_name, "save-", ".uss")) {
            /* left over by a session that ended while saving */
            if ((path = str_printf("%s/%s", slot_dir, de->d_name)) && !unlink(path))
                removed++;
            free(path);
            continue;
        }
        if (has_affixes(de->d_name, "snap-", ".uss" SNAP_NO_START)) {
            /* the mark of a snapshot that is gone (pruned, stale) */
            if ((path = str_printf("%s/%s", slot_dir, de->d_name))) {
                path[strlen(path) - strlen(SNAP_NO_START)] = 0;
                if (access(path, F_OK) && errno == ENOENT) {
                    strcat(path, SNAP_NO_START);
                    unlink(path);
                }
            }
            free(path);
            continue;
        }
        if (!has_affixes(de->d_name, "snap-", ".uss"))
            continue;
        path = str_printf("%s/%s", slot_dir, de->d_name);
        if (!path || stat(path, &st) || !S_ISREG(st.st_mode)) {
            free(path);
            continue;
        }
        if (n == cap) {
            struct snap_entry *nv = realloc(v, (cap = cap ? 2 * cap : 16) * sizeof *v);

            if (!nv) {
                free(path);
                break;
            }
            v = nv;
        }
        v[n].path = path;
        v[n++].mtime = st.st_mtim;
    }
    closedir(d);
    if (n)
        qsort(v, n, sizeof *v, snap_newer);
    for (i = 0; i < n; i++) {
        if (i >= keep && !unlink(v[i].path)) {
            char *mark = str_printf("%s" SNAP_NO_START, v[i].path);

            if (mark)
                unlink(mark);
            free(mark);
            removed++;
        }
        free(v[i].path);
    }
    free(v);
    return removed;
}

unsigned long long amiga_emulation_snapshot_owner(const char *owner)
{
    unsigned long long h;
    char *real;
    const char *s;

    if (!owner || !*owner)
        return 0;
    /* the same directory through another path (a link) is the same owner */
    real = realpath(owner, NULL);
    s = real ? real : owner;
    h = fnv(0xcbf29ce484222325ULL, s, strlen(s));
    free(real);
    return h ? h : 1;   /* 0 is "no owner" */
}

char *amiga_emulation_snapshot_name(const char *owner, unsigned long long id,
                                    unsigned long long key)
{
    return str_printf("snap-%016llx-%016llx-%016llx.uss", amiga_emulation_snapshot_owner(owner), id,
                      key);
}

int amiga_emulation_snapshot_drop_stale(const char *slot_dir, const char *owner,
                                        unsigned long long id, unsigned long long key)
{
    DIR *d = opendir(slot_dir);
    struct dirent *de;
    unsigned long long o = amiga_emulation_snapshot_owner(owner);
    char same[64], current[80], old[32];
    int removed = 0;

    if (!d)
        return -1;
    snprintf(same, sizeof same, "snap-%016llx-%016llx-", o, id);
    snprintf(current, sizeof current, "snap-%016llx-%016llx-%016llx.uss", o, id, key);
    snprintf(old, sizeof old, "snap-%016llx-", o);
    while ((de = readdir(d)) != NULL) {
        size_t n = strlen(de->d_name);
        char *path;
        struct stat st;

        /* this configuration with another key, or the owner's snapshots
           of the names before the configuration id (snap-OWNER-KEY.uss:
           no configuration tells whether they are still current) */
        if (!strcmp(de->d_name, current)
            || !(has_affixes(de->d_name, same, ".uss")
                 || (has_affixes(de->d_name, old, ".uss") && n == strlen(old) + 16 + 4)))
            continue;
        path = str_printf("%s/%s", slot_dir, de->d_name);
        if (path && !lstat(path, &st) && S_ISREG(st.st_mode) && !unlink(path))
            removed++;
        free(path);
    }
    closedir(d);
    return removed;
}

/* the snapshots of the owner with hash o (snap-O-*.uss, left-over
   save-O-*.uss) in one slot directory; the number removed */
static int purge_slot(const char *slot_dir, unsigned long long o)
{
    DIR *d = opendir(slot_dir);
    struct dirent *de;
    char snap[32], save[32];
    int removed = 0;

    if (!d)
        return 0;
    snprintf(snap, sizeof snap, "snap-%016llx-", o);
    snprintf(save, sizeof save, "save-%016llx-", o);
    while ((de = readdir(d)) != NULL) {
        char *path;
        struct stat st;

        int mark = has_affixes(de->d_name, snap, ".uss" SNAP_NO_START);

        if (!mark && !has_affixes(de->d_name, snap, ".uss") && !has_affixes(de->d_name, save, ".uss"))
            continue;
        path = str_printf("%s/%s", slot_dir, de->d_name);
        if (path && !lstat(path, &st) && S_ISREG(st.st_mode) && !unlink(path) && !mark)
            removed++;
        free(path);
    }
    closedir(d);
    return removed;
}

int amiga_emulation_snapshot_no_start(const char *snap_path, int started)
{
    char *mark = str_printf("%s" SNAP_NO_START, snap_path);
    int r;

    if (!mark)
        return -1;
    if (started) {
        unlink(mark);
        r = 0;
    } else if (!access(mark, F_OK)) {
        /* the second restore in a row without a start: the state never starts */
        unlink(snap_path);
        unlink(mark);
        r = 1;
    } else {
        r = write_file(mark, "") ? -1 : 0;
    }
    free(mark);
    return r;
}

/* the path of the mark of owner and configuration id in the slot directory */
static char *use_mark(const char *slots_dir, unsigned long long owner, unsigned long long id)
{
    return str_printf("%s/use-%016llx-%016llx", slots_dir, owner, id);
}

int amiga_emulation_snapshot_shared(const char *slots_dir, const char *owner,
                                    unsigned long long id, unsigned window)
{
    char *mark = use_mark(slots_dir, amiga_emulation_snapshot_owner(owner), id);
    struct stat st;
    struct timespec t;
    int shared = 0, r;

    if (!mark)
        return -1;
    clock_gettime(CLOCK_REALTIME, &t);
    if (!stat(mark, &st) && S_ISREG(st.st_mode))
        shared = st.st_mtim.tv_sec <= t.tv_sec && t.tv_sec - st.st_mtim.tv_sec <= (time_t)window;
    r = access(mark, F_OK) ? write_file(mark, "") : utimensat(AT_FDCWD, mark, NULL, 0);
    free(mark);
    return r ? -1 : shared;
}

int amiga_emulation_snapshot_purge(const char *owner)
{
    unsigned long long o = amiga_emulation_snapshot_owner(owner);
    char *dir = slots_dir();
    DIR *d = dir ? opendir(dir) : NULL;
    struct dirent *de;
    char use[32];
    int removed = 0;

    if (!d) {
        free(dir);
        return -1;
    }
    snprintf(use, sizeof use, "use-%016llx-", o);
    while ((de = readdir(d)) != NULL) {
        const char *k = de->d_name + 5;
        char *slot;
        struct stat st;

        /* the owner's marks of the configurations used (amiga_emulation_snapshot_shared) */
        if (!strncmp(de->d_name, use, strlen(use))) {
            if ((slot = str_printf("%s/%s", dir, de->d_name)) && !lstat(slot, &st)
                && S_ISREG(st.st_mode))
                unlink(slot);
            free(slot);
            continue;
        }
        /* slot-K, K a number (not slot-K.lock) */
        if (strncmp(de->d_name, "slot-", 5) || !*k || strspn(k, "0123456789") != strlen(k))
            continue;
        slot = str_printf("%s/%s", dir, de->d_name);
        if (slot && !lstat(slot, &st) && S_ISDIR(st.st_mode))
            removed += purge_slot(slot, o);
        free(slot);
    }
    closedir(d);
    free(dir);
    return removed;
}

/* one line into the work directory's snapshot.log */
static void snap_log(struct amiga_emulation *e, const char *fmt, ...)
{
    char *path = str_printf("%s/" SNAP_LOG, e->work_dir);
    FILE *f = path ? fopen(path, "a") : NULL;
    va_list ap;

    free(path);
    if (!f)
        return;
    fprintf(f, "%6.2f ", now() - e->t0);
    va_start(ap, fmt);
    vfprintf(f, fmt, ap);
    va_end(ap);
    fputc('\n', f);
    fclose(f);
}

/* SNAP: for a start: empty, with the waiter */
static int snap_prepare(struct amiga_emulation *e)
{
    char *path = str_printf("%s/" SNAP_WAITER, e->ctl_dir);
    int r = !path || fresh_dir(e->ctl_dir) || write_bytes(path, snap_waiter, sizeof snap_waiter);

    free(path);
    return r ? -1 : 0;
}

/* SNAP:job.script (complete before the waiter can see it): the start mark,
   the clock, the test's script */
static int snap_write_job(struct amiga_emulation *e)
{
    char clock[64], *tmp = str_printf("%s/job.tmp", e->ctl_dir);
    char *dst = str_printf("%s/" SNAP_JOB, e->ctl_dir), *text;
    int r;

    if (e->date_from_host) {
        /* the a500 template: SetClock LOAD takes about 1.8 s under
           Kickstart 1.3, Date is at once (dd-Mon-yy in English, as 1.3
           reads it; 2.04's Date reads the same, a500-204) */
        static const char mon[][4] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                       "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };
        time_t t = time(NULL);
        struct tm tm;

        localtime_r(&t, &tm);
        snprintf(clock, sizeof clock, "DATE %02d-%s-%02d %02d:%02d:%02d\n", tm.tm_mday,
                 mon[tm.tm_mon], tm.tm_year % 100, tm.tm_hour, tm.tm_min, tm.tm_sec);
    } else {
        snprintf(clock, sizeof clock, "SETCLOCK LOAD\n");
    }
    /* SNAP:started only once TEST: takes a file: a restored state whose
       TEST: does not work (seen once, cause unknown) gets no start and
       is dropped (the session boots cold, restore_until).  The test of
       this check names another volume (AMIGA_EMULATION_SNAP_CHECK_VOLUME) */
    const char *vol = getenv("AMIGA_EMULATION_SNAP_CHECK_VOLUME");

    if (!vol || !*vol)
        vol = "TEST";
    text = str_printf("ECHO >%s:" SNAP_TESTCHECK " \"\"\n"
                      "IF EXISTS %s:" SNAP_TESTCHECK "\n"
                      "DELETE %s:" SNAP_TESTCHECK " QUIET\n"
                      "ECHO >" SNAP_VOLUME ":" SNAP_STARTED " \"started\"\n"
                      "ENDIF\n%s%s", vol, vol, vol, clock, e->job);
    r = !tmp || !dst || !text || write_file(tmp, text) || rename(tmp, dst) ? -1 : 0;
    free(tmp);
    free(dst);
    free(text);
    return r;
}

/* SAVESTATE into path, its configuration into cfg: 1 if the file is
   complete */
static int save_state(struct amiga_emulation *e, const char *path, const char *cfg)
{
    const char *cmd[] = { "SAVESTATE", path, cfg, NULL };
    char reply[256];
    /* the reply may come before the file is complete: wait until its
       size stays the same for 0.2 s (at most 5 s) */
    double until;
    off_t last = -1;
    struct stat st;

    if (command_wait(e, cmd, reply, sizeof reply, 5))
        return 0;
    until = now() + 5;
    while (now() < until) {
        sleep_ms(200);
        if (!stat(path, &st) && st.st_size > 0 && st.st_size == last)
            break;
        last = stat(path, &st) ? -1 : st.st_size;
    }
    return !stat(path, &st) && st.st_size > 0 && st.st_size == last;
}

/* the seconds a restore has to reach SNAP:started */
static double restore_grace(void)
{
    const char *v = getenv("AMIGA_EMULATION_SNAP_RESTORE_GRACE");
    double s = v ? strtod(v, NULL) : 0;

    return s > 0 ? s : SNAP_RESTORE_GRACE;
}

/* SAVESTATE into snap_path (through a temporary name), then the oldest
   snapshots of the slot beyond AMIGA_EMULATION_SNAP_KEEP removed */
static int snap_save(struct amiga_emulation *e)
{
    char *tmp = str_printf("%s/save-%016llx-%016llx-%016llx.uss", e->slot_dir, e->snap_owner,
                           e->snap_id, e->snap_key);
    char *cfg = str_printf("%s/snapshot.uae", e->work_dir);
    int saved = tmp && cfg && save_state(e, tmp, cfg) && !rename(tmp, e->snap_path);

    snap_log(e, saved ? "saved %s" : "not saved %s", e->snap_path);
    if (tmp)
        unlink(tmp);
    if (cfg)
        unlink(cfg);
    free(tmp);
    free(cfg);
    if (saved) {
        /* the state this one replaces: the same configuration of the same
           owner from inputs that have changed since; a mark of the state
           of the same name before (amiga_emulation_snapshot_no_start) */
        int stale;

        e->saves++;
        amiga_emulation_snapshot_no_start(e->snap_path, 1);
        stale = amiga_emulation_snapshot_drop_stale(e->slot_dir, getenv("AMIGA_EMULATION_OWNER"),
                                                    e->snap_id, e->snap_key);
        if (stale > 0)
            snap_log(e, "removed %d stale snapshot%s", stale, stale == 1 ? "" : "s");
        amiga_emulation_snapshot_prune(e->slot_dir, AMIGA_EMULATION_SNAP_KEEP);
    }
    return saved;
}

/* the slot's TEST: and mounts: empty directories; prologue: with
   TEST:run.script for the session that saves the state.  For the others
   snap_bind mounts the session's directories there. */
static int snap_dirs(struct amiga_emulation *e, int prologue)
{
    size_t i;

    for (i = 0; i <= e->nmounts; i++) {
        char *path = i ? slot_path(e->slot_dir, "mnt", i - 1) : slot_path(e->slot_dir, "test", (size_t)-1);
        int r;

        remove_path(path);
        r = !path || mkdir(path, 0700);
        if (!r && prologue && !i) {
            /* the prologue, as the session's TEST: has it */
            char *rs = str_printf("%s/run.script", path);

            r = !rs || write_file(rs, snap_prologue);
            free(rs);
        }
        free(path);
        if (r)
            return -1;
    }
    return 0;
}

/* In the child that becomes Amiberry: the session's directories mounted on
   the slot's, visible to this process only.  Since 8.6.2 Amiberry restores
   a directory drive only if the configuration names the path of the state,
   after resolving links, so links to the session's directories do not
   work.  0 = done, or nothing to mount. */
static int snap_bind(const struct amiga_emulation *e)
{
#ifdef __linux__
    size_t i;

    if (e->snap != SNAP_RESTORING && e->snap != SNAP_STARTING)
        return 0;
    if (own_mounts())
        return -1;
    for (i = 0; i <= e->nmounts; i++) {
        char *path = i ? slot_path(e->slot_dir, "mnt", i - 1) : slot_path(e->slot_dir, "test", (size_t)-1);
        int r = !path || mount(i ? e->mount_dirs[i - 1] : e->real_test_dir, path, NULL, MS_BIND | MS_REC, NULL);

        free(path);
        if (r)
            return -1;
    }
#else
    (void)e;
#endif
    return 0;
}

/* removes the slot's SNAP:, TEST: and mounts */
static void snap_clear(struct amiga_emulation *e)
{
    size_t i;

    if (!e->slot_dir)
        return;
    if (e->ctl_dir)
        remove_path(e->ctl_dir);
    for (i = 0; i <= e->nmounts; i++) {
        char *path = i ? slot_path(e->slot_dir, "mnt", i - 1) : slot_path(e->slot_dir, "test", (size_t)-1);

        if (path)
            remove_path(path);
        free(path);
    }
}

/* the end: TEST:run.script the test's script again (as without snapshot),
   the slot's directories removed */
static void snap_finish(struct amiga_emulation *e)
{
    char *path = str_printf("%s/run.script", e->test_dir);

    if (path && e->cold_job)
        write_file(path, e->cold_job);
    free(path);
    snap_clear(e);
    e->snap = SNAP_OFF;
}

/* back to a session without snapshot (the configuration, TEST:run.script
   as without it); 0 = done */
static int snap_off(struct amiga_emulation *e)
{
    char *path = str_printf("%s/amiberry.uae", e->work_dir);
    int r = !path || !e->cold_cfg || write_file(path, e->cold_cfg);

    free(path);
    snap_finish(e);
    return r ? -1 : 0;
}

/* snapshot mode for this run, if it can have it: the configuration with
   the slot's paths into *cfg, the slot's directories; 0 with e->snap set,
   -1: boot cold */
static int snap_setup(struct amiga_emulation *e, const struct amiga_emulation_params *p,
                      const char *emulation_dir, int index, char **cfg)
{
    char *dir = slots_dir(), *name, err[256];
    size_t i;
    int shared;

    *cfg = NULL;
    e->slot_dir = dir ? str_printf("%s/slot-%d", dir, index) : NULL;
    free(dir);
    if (!e->slot_dir || (mkdir(e->slot_dir, 0700) && errno != EEXIST)) {
        snap_log(e, "cold: no slot directory");
        return -1;
    }
    if (!can_bind(e->slot_dir)) {
        snap_log(e, "cold: no mounts of its own (user namespaces not allowed?)");
        return -1;
    }
    e->ctl_dir = slot_path(e->slot_dir, "ctl", (size_t)-1);
    if (!(*cfg = amiga_emulation_snapshot_config(p, emulation_dir, e->slot_dir, err, sizeof err))) {
        snap_log(e, "cold: %s", err);
        return -1;
    }
    e->snap_key = amiga_emulation_snapshot_key(*cfg, e->slot_dir, p->machine, e->amiberry);
    e->snap_id = amiga_emulation_snapshot_config_id(p);
    e->snap_owner = amiga_emulation_snapshot_owner(getenv("AMIGA_EMULATION_OWNER"));
    name = amiga_emulation_snapshot_name(getenv("AMIGA_EMULATION_OWNER"), e->snap_id, e->snap_key);
    e->snap_path = name ? str_printf("%s/%s", e->slot_dir, name) : NULL;
    free(name);
    e->real_test_dir = realpath(e->test_dir, NULL);
    e->mount_dirs = calloc(p->nmounts + 1, sizeof *e->mount_dirs);
    for (i = 0; e->mount_dirs && i < p->nmounts; i++)
        if (!(e->mount_dirs[i] = realpath(p->mounts[i].host_dir, NULL)))
            break;
    e->mount_rw = calloc(p->nmounts + 1, 1);
    for (size_t k = 0; e->mount_rw && k < i; k++)
        e->mount_rw[k] = p->mounts[k].writable != 0;
    e->nmounts = i;
    if (!e->ctl_dir || !e->snap_path || !e->real_test_dir || !e->mount_dirs || i < p->nmounts) {
        snap_log(e, "cold: no slot paths (a mount directory missing?)");
        free(*cfg);
        *cfg = NULL;
        return -1;
    }
    /* a file that is no savestate is removed: a restore of it would not
       start (Amiberry boots instead), the session saves anew */
    if (file_exists(e->snap_path) && !is_savestate(e->snap_path)) {
        snap_log(e, "not a savestate, removed: %s", e->snap_path);
        unlink(e->snap_path);
    }
    /* a slot without the snapshot saves one only for a configuration that
       another session has used lately (amiga_emulation.h); the mark is
       this session's use either way */
    dir = slots_dir();
    shared = dir ? amiga_emulation_snapshot_shared(dir, getenv("AMIGA_EMULATION_OWNER"), e->snap_id,
                                                   AMIGA_EMULATION_SNAP_SHARED_WINDOW)
                 : -1;
    free(dir);
    e->snap = file_exists(e->snap_path) ? SNAP_RESTORING : shared ? SNAP_CREATING : SNAP_STARTING;
    if (snap_dirs(e, e->snap == SNAP_CREATING) || snap_prepare(e)) {
        snap_log(e, "cold: cannot prepare the slot directory %s", e->slot_dir);
        snap_finish(e);
        free(*cfg);
        *cfg = NULL;
        return -1;
    }
    return 0;
}

/* the mode of the crash check for p (amiga_emulation.h): 0, or -1 with
   a message for a value of AMIGA_EMULATION_CRASH_CHECK it does not know */
static int crash_mode_of(const struct amiga_emulation_params *p, int *mode, char *err, size_t errlen)
{
    const char *v = getenv("AMIGA_EMULATION_CRASH_CHECK");

    if (!v || !*v)
        v = AMIGA_EMULATION_CRASH_CHECK_DEFAULT;
    if (!strcmp(v, "on"))
        *mode = CRASH_ON;
    else if (!strcmp(v, "record"))
        *mode = CRASH_RECORD;
    else if (!strcmp(v, "off"))
        *mode = CRASH_OFF;
    else {
        set_err(err, errlen, "AMIGA_EMULATION_CRASH_CHECK=%s: not on, record or off", v);
        return -1;
    }
    if (p->crash_check)
        *mode = CRASH_OFF;
    return 0;
}

static int snap_date_from_host(const struct amiga_emulation_params *p)
{
    const struct machine *m = find_machine(p->machine);

    return m && m->template_text == a500_uae;
}

/* a graphics card (gfxcard_size=): its state is not in a snapshot - after a
   restore uaegfx.card is missing, or the first program that ends takes a
   line F exception in the ROM of the UAE - so such a session boots cold */
static int has_card(const struct amiga_emulation_params *p)
{
    size_t i;
    int card = 0;

    for (i = 0; i < p->nchanges; i++)
        if (!strcmp(p->changes[i].key, "gfxcard_size"))
            card = p->changes[i].value && strcmp(p->changes[i].value, "0");
    return card;
}

struct amiga_emulation *amiga_emulation_start(const struct amiga_emulation_params *p,
                                              char *err, size_t errlen)
{
    static const char *const subs[] = { "test", "xdg", "xdg/config", "xdg/data", "xdg/state",
                                        "xdg/cache", NULL };
    const char *emulation_dir = p->emulation_dir ? p->emulation_dir : getenv("AMIGA_EMULATION_DIR");
    struct amiga_emulation *e = calloc(1, sizeof *e);
    char *cfg = NULL, *script = NULL, *path;
    struct sockaddr_un sa;
    const char *statefile = NULL;
    int slot_index = -1, mode;

    no_slot = 0;
    if (crash_mode_of(p, &mode, err, errlen)) {
        free(e);
        return NULL;
    }
    if (!emulation_dir || !*emulation_dir)
        emulation_dir = AMIGA_EMULATION_DIR_DEFAULT;
    /* no Amiberry (not in PATH): fail before anything is made, so that the
       callers skip like for a missing ROM, instead of a session that ends as
       "exited early" */
    if (!(path = find_program(p->amiberry ? p->amiberry : "amiberry"))) {
        set_err(err, errlen, "%s not found in PATH", p->amiberry ? p->amiberry : "amiberry");
        free(e);
        return NULL;
    }
    free(path);
    if (!e) {
        set_err(err, errlen, "out of memory");
        return NULL;
    }
    e->status = AMIGA_EMULATION_FAILED;
    e->slot = -1;
    if (p->work_dir) {
        e->work_dir = strdup(p->work_dir);
    } else {
        const char *tmp = getenv("TMPDIR");

        e->work_dir = str_printf("%s/amiga-emulation-XXXXXX", tmp && *tmp ? tmp : "/tmp");
        if (e->work_dir && !mkdtemp(e->work_dir)) {
            set_err(err, errlen, "cannot create a work directory: %s", strerror(errno));
            goto fail;
        }
        e->own_work_dir = 1;
    }
    if (!e->work_dir || mkdirs(e->work_dir, subs)) {
        set_err(err, errlen, "cannot create the work directory %s", e->work_dir ? e->work_dir : "");
        goto fail;
    }
    e->test_dir = str_printf("%s/test", e->work_dir);
    if (e->test_dir && coverage_dir() && amiga_emulation_cov_prepare(e->test_dir)) {
        set_err(err, errlen, "cannot create %s/cov", e->test_dir);
        goto fail;
    }
    e->t0 = now();
    path = str_printf("%s/" SNAP_LOG, e->work_dir);
    if (path)
        unlink(path);
    free(path);
    e->runtime_dir = make_runtime_dir();
    e->socket_path = e->runtime_dir ? str_printf("%s/amiberry.sock", e->runtime_dir) : NULL;
    if (!e->test_dir || !e->socket_path || strlen(e->socket_path) >= sizeof sa.sun_path) {
        set_err(err, errlen, "cannot create the runtime directory");
        goto fail;
    }
    if (!(e->home_dir = amiberry_home())) {
        set_err(err, errlen, "cannot create Amiberry's home directory beside the emulator slots: %s",
                strerror(errno));
        goto fail;
    }

    if (!(cfg = amiga_emulation_config(p, emulation_dir, e->test_dir, err, errlen)))
        goto fail;
    if (check_files(cfg, err, errlen))
        goto fail;
    path = str_printf("%s/amiberry.uae", e->work_dir);
    if (!path || write_file(path, cfg)) {
        set_err(err, errlen, "cannot write the configuration");
        free(path);
        goto fail;
    }
    free(path);
    path = str_printf("%s/" STARTED_FILE, e->test_dir);
    if (path)
        unlink(path);
    free(path);
    script = amiga_emulation_script(p->script);
    path = str_printf("%s/run.script", e->test_dir);
    if (!script || !path || write_file(path, script)) {
        set_err(err, errlen, "cannot write TEST:run.script");
        free(path);
        goto fail;
    }
    free(path);

    e->slot_from = now();
    if ((e->slot = take_slot(&slot_index, &e->slot_lock, err, errlen)) < 0)
        goto fail;
    if (slot_index >= 0 && !e->slot_lock) {
        set_err(err, errlen, "out of memory");
        goto fail;
    }
    e->slot_got = now();
    e->machine = strdup(p->machine ? p->machine : "a1200");
    active_runs++;
    e->counted = 1;
    e->parent = getpid();
    e->timeout = p->timeout ? p->timeout : 60;
    e->hang_after = p->hang_after;
    e->hang_arm = p->hang_arm ? strdup(p->hang_arm) : NULL;
    e->crash_mode = mode;
    e->crash_grace = p->crash_grace ? p->crash_grace : AMIGA_EMULATION_CRASH_GRACE;
    e->end_on_alert = p->end_on_alert != 0;
    e->amiberry = p->amiberry ? p->amiberry : "amiberry";
    e->check_version = !p->amiberry;
    e->visible = p->visible || env_on("AMIGA_EMULATION_VISIBLE");
    e->log_on = p->log || env_on("AMIGA_EMULATION_LOG");
    if (!p->cold && !has_card(p) && snapshot_wanted() && slot_index >= 0) {
        char *scfg = NULL;

        e->date_from_host = snap_date_from_host(p);
        if (!(e->job = script_text(p->script, 0)) || !(e->cold_job = strdup(script))
            || !(e->cold_cfg = strdup(cfg))) {
            set_err(err, errlen, "out of memory");
            goto fail;
        }
        if (!snap_setup(e, p, emulation_dir, slot_index, &scfg)) {
            char *cp = str_printf("%s/amiberry.uae", e->work_dir);
            char *rp = str_printf("%s/run.script", e->test_dir);
            int bad = !cp || !rp || write_file(cp, scfg) || write_file(rp, snap_prologue);

            free(cp);
            free(rp);
            free(scfg);
            /* a restore gets its job once the crash check is armed (the
               supervisor): the restored machine starts it within 40 ms */
            e->job_pending = e->snap == SNAP_RESTORING && e->crash_mode != CRASH_OFF;
            if (bad || (e->snap != SNAP_CREATING && !e->job_pending && snap_write_job(e))) {
                set_err(err, errlen, "cannot write the files of the snapshot mode");
                goto fail;
            }
            if (e->snap == SNAP_RESTORING) {
                statefile = e->snap_path;
                set_use(e, AMIGA_EMULATION_SNAP_RESTORED);
                /* the newest use first when the slot's snapshots are pruned */
                utimensat(AT_FDCWD, e->snap_path, NULL, 0);
                e->restore_until = now() + restore_grace();
                snap_log(e, "restore %s", e->snap_path);
            } else if (e->snap == SNAP_STARTING) {
                /* the job is there before the boot: the waiter runs it at once */
                snap_log(e, "boot, no snapshot (first use of the configuration lately)");
                set_use(e, AMIGA_EMULATION_SNAP_SINGLE);
            } else {
                snap_log(e, "boot cold, save %s", e->snap_path);
                set_use(e, AMIGA_EMULATION_SNAP_FIRST_SAVE);
            }
        }
    }
    if (getenv("AMIGA_EMULATION_SHOTS"))
        e->shots = strtod(getenv("AMIGA_EMULATION_SHOTS"), NULL);
    if (!(e->shots > 0))
        e->shots = 0;
    if (e->shots && mkdirs(e->work_dir, (const char *const[]){ "shots", NULL }))
        e->shots = 0;
    e->next_shot = now() + e->shots;
    e->timeout_state = env_on("AMIGA_EMULATION_TIMEOUT_STATE");
    path = str_printf("%s/amiberry.log", e->work_dir);
    if (path)
        unlink(path);
    free(path);
    if (start_supervisor(e, statefile, err, errlen))
        goto fail;
    free(cfg);
    free(script);
    return e;

fail:
    free(cfg);
    free(script);
    amiga_emulation_free(e);
    if (no_slot)
        errno = EAGAIN;
    return NULL;
}

const char *amiga_emulation_test_dir(const struct amiga_emulation *e)
{
    return e->test_dir;
}

const char *amiga_emulation_work_dir(const struct amiga_emulation *e)
{
    return e->work_dir;
}

/* the caller: reaps the supervisor if it has ended; 1 = ended */
static int sup_ended(struct amiga_emulation *e)
{
    if (!e->sup_reaped && e->sup > 0 && waitpid(e->sup, NULL, WNOHANG) == e->sup)
        e->sup_reaped = 1;
    return e->sup_reaped;
}

/* reaps Amiberry if it has ended; 1 = ended.  On the caller's side: the
   session has ended (the supervisor runs Amiberry). */
static int reaped(struct amiga_emulation *e)
{
    if (e->sup > 0)
        return atomic_load(&e->sh->finished) || sup_ended(e);
    if (!e->exited && e->pid > 0 && waitpid(e->pid, NULL, WNOHANG) == e->pid)
        e->exited = 1;
    return e->exited;
}

/* one command over the control socket: wait seconds for the connection,
   reply_wait for the answer */
static int command_io(struct amiga_emulation *e, const char *const *args, char *reply, size_t len,
                      double wait, double reply_wait)
{
    struct sockaddr_un sa;
    double until = now() + wait;
    struct sb line = { 0 };
    size_t i, got = 0;
    int fd = -1;

    if (len)
        *reply = 0;
    for (i = 0; args[i]; i++) {
        if (i)
            sb_str(&line, "\t");
        sb_str(&line, args[i]);
    }
    sb_str(&line, "\n");
    if (line.bad)
        return -1;

    memset(&sa, 0, sizeof sa);
    sa.sun_family = AF_UNIX;
    strncpy(sa.sun_path, e->socket_path, sizeof sa.sun_path - 1);
    for (;;) {
        fd = socket(AF_UNIX, SOCK_STREAM, 0);
        if (fd >= 0 && connect(fd, (struct sockaddr *)&sa, sizeof sa) == 0)
            break;
        if (fd >= 0)
            close(fd);
        fd = -1;
        if (reaped(e) || now() > until) {
            free(line.p);
            return -1;
        }
        sleep_ms(100);
    }
    if (write(fd, line.p, line.n) != (ssize_t)line.n) {
        free(line.p);
        close(fd);
        return -1;
    }
    free(line.p);
    /* one reply line */
    until = now() + reply_wait;
    while (len && got < len - 1) {
        struct pollfd pfd = { fd, POLLIN, 0 };
        ssize_t n;

        if (poll(&pfd, 1, 200) <= 0) {
            if (now() > until)
                break;
            continue;
        }
        n = read(fd, reply + got, len - 1 - got);
        if (n <= 0)
            break;
        got += (size_t)n;
        reply[got] = 0;
        if (memchr(reply, '\n', got))
            break;
    }
    close(fd);
    if (len) {
        reply[got] = 0;
        reply[strcspn(reply, "\r\n")] = 0;
    }
    return len && !strncmp(reply, "OK", 2) ? 0 : 1;
}

static int command_wait(struct amiga_emulation *e, const char *const *args, char *reply,
                        size_t len, double wait)
{
    return command_io(e, args, reply, len, wait, 10);
}

int amiga_emulation_command(struct amiga_emulation *e, const char *const *args, char *reply,
                            size_t len)
{
    return command_wait(e, args, reply, len, 20);
}

/* SIGTERM to the group, SIGKILL after the grace time */
static void stop_group_for(struct amiga_emulation *e, double grace)
{
    double until = now() + grace;

    if (e->pid <= 0 || e->exited)
        return;
    kill(-e->pid, SIGTERM);
    while (!reaped(e) && now() < until)
        sleep_ms(100);
    if (!e->exited) {
        kill(-e->pid, SIGKILL);
        waitpid(e->pid, NULL, 0);
        e->exited = 1;
    }
}

static void stop_group(struct amiga_emulation *e)
{
    stop_group_for(e, KILL_GRACE);
}

#ifdef __linux__
/* state, utime + stime and name of a thread from /proc/PID/task/TID/stat;
   0 if it cannot be read */
static int thread_stat(const char *path, char *state, unsigned long long *ticks, char *comm,
                       size_t commlen)
{
    char buf[1024], *open_, *close_, *p;
    unsigned long long ut, st;
    FILE *f = fopen(path, "r");
    size_t n;
    int i;

    if (!f)
        return 0;
    n = fread(buf, 1, sizeof buf - 1, f);
    fclose(f);
    buf[n] = 0;
    if (!(open_ = strchr(buf, '(')) || !(close_ = strrchr(buf, ')')) || close_ < open_)
        return 0;
    n = (size_t)(close_ - open_ - 1);
    if (n >= commlen)
        n = commlen - 1;
    memcpy(comm, open_ + 1, n);
    comm[n] = 0;
    /* behind ")": 3 state, then 4..13, 14 utime, 15 stime */
    p = close_ + 2;
    *state = *p;
    for (i = 3; i < 14 && p; i++)
        p = strchr(p + 1, ' ');
    if (!p || sscanf(p, " %llu %llu", &ut, &st) != 2)
        return 0;
    *ticks = ut + st;
    return 1;
}

/* Amiberry's threads at the limit: name, state, CPU ticks in one second
   (100 = one core busy) and the kernel function a waiting one is in */
static void report_threads(struct amiga_emulation *e, struct sb *b)
{
    enum { MAXT = 128 };
    long tid[MAXT];
    unsigned long long ticks[MAXT];
    char *dir = str_printf("/proc/%ld/task", (long)e->pid);
    DIR *d = dir ? opendir(dir) : NULL;
    struct dirent *de;
    int n = 0, i;

    if (!d) {
        sb_str(b, "threads: cannot read /proc\n");
        free(dir);
        return;
    }
    while ((de = readdir(d)) && n < MAXT) {
        char comm[64], state, *path;

        if (de->d_name[0] == '.')
            continue;
        tid[n] = strtol(de->d_name, NULL, 10);
        path = str_printf("%s/%ld/stat", dir, tid[n]);
        if (path && thread_stat(path, &state, &ticks[n], comm, sizeof comm))
            n++;
        free(path);
    }
    closedir(d);
    sleep_ms(1000);
    sb_str(b, "threads (tid name state ticks/s wchan):\n");
    for (i = 0; i < n; i++) {
        char comm[64], state = '?', wchan[128] = "", *path, *line;
        unsigned long long t = ticks[i];
        FILE *f;

        path = str_printf("%s/%ld/stat", dir, tid[i]);
        if (!path || !thread_stat(path, &state, &t, comm, sizeof comm)) {
            free(path);
            continue;
        }
        free(path);
        path = str_printf("%s/%ld/wchan", dir, tid[i]);
        if (path && (f = fopen(path, "r"))) {
            size_t k = fread(wchan, 1, sizeof wchan - 1, f);

            wchan[k] = 0;
            fclose(f);
        }
        free(path);
        line = str_printf("  %ld %s %c %llu %s\n", tid[i], comm, state, t - ticks[i],
                          *wchan ? wchan : "-");
        if (line)
            sb_str(b, line);
        free(line);
    }
    free(dir);
}
#endif

/* the emulated CPU at the end (GET_CPU_REGS: "OK\tD0=...\tPC=...\tSR=..."):
   its registers, and whether Amiberry has halted it: the answer is that of
   the supervisor's last poll (amiga_emulation_cpu_halted; cpu_halt sets
   the interrupt mask to 7, in user or supervisor mode, and the CPU runs no
   more, e.g. after a jump to no memory) */
static void report_cpu(struct amiga_emulation *e, struct sb *b)
{
    static const char *const cmd[] = { "GET_CPU_REGS", NULL };
    char reply[sizeof e->cpu_regs], *p;
    int halted;

    if (command_wait(e, cmd, reply, sizeof reply, 2) || strncmp(reply, "OK\t", 3)) {
        sb_str(b, "cpu: no answer\n");
        return;
    }
    halted = amiga_emulation_cpu_halted(e->cpu_regs, reply);
    for (p = reply; *p; p++)
        if (*p == '\t' || *p == '\n')
            *p = ' ';
    sb_str(b, "cpu:");
    sb_str(b, reply + 2);
    sb_str(b, "\n");
    sb_str(b, halted ? "cpu state: halted (a double fault of the program or an emulator\n"
                       "  failure; interrupt mask 7, the registers as at the last poll)\n"
                     : "cpu state: running\n");
}

struct crash_record;
static void crash_line(const struct crash_record *c, char *buf, size_t len);

/* at the time limit or a halt with AMIGA_EMULATION_TIMEOUT_STATE: how
   the session ended, whether Amiberry still answers, its threads (Linux)
   and the emulated machine's state (timeout.uss, its configuration
   timeout.uae; Amiberry loads it), as timeout.txt in the work directory */
static void timeout_report(struct amiga_emulation *e, int shot_answered)
{
    struct sb b = { 0 };
    char *uss = str_printf("%s/timeout.uss", e->work_dir);
    char *cfg = str_printf("%s/timeout.uae", e->work_dir);
    char *txt = str_printf("%s/timeout.txt", e->work_dir);
    int saved;

    sb_str(&b, e->status == AMIGA_EMULATION_HALT    ? "end: halt\n"
               : e->status == AMIGA_EMULATION_CRASH ? "end: crash\n"
                                                    : "end: timeout\n");
    if (e->crash.crashed) {
        char line[160];

        crash_line(&e->crash, line, sizeof line);
        sb_str(&b, line);
        sb_str(&b, "\n");
    }
    sb_str(&b, shot_answered ? "screenshot: answered\n" : "screenshot: no answer\n");
    if (e->hung)
        sb_str(&b, "hang: the job changed no file in TEST: and the writable mounts for the time of hang_after\n");
    report_cpu(e, &b);
#ifdef __linux__
    report_threads(e, &b);
#endif
    saved = uss && cfg && save_state(e, uss, cfg);
    sb_str(&b, saved ? "state: timeout.uss\n" : "state: not saved\n");
    if (txt && !b.bad)
        write_file(txt, b.p);
    free(b.p);
    free(uss);
    free(cfg);
    free(txt);
}

/* ---------------------------------------------------------- supervisor */

/* SIGTERM to the supervisor: amiga_emulation_free before the end */
static volatile sig_atomic_t stop_asked;

static void on_term(int sig)
{
    (void)sig;
    stop_asked = 1;
}

/* the halt check: the CPU's registers (GET_CPU_REGS), compared with the
   last answer; e->cpu_halted counts the answers in a row that showed the
   CPU halted (amiga_emulation_cpu_halted).  No answer (Amiberry starts,
   or is busy): the count starts again. */
static void poll_cpu(struct amiga_emulation *e)
{
    static const char *const cmd[] = { "GET_CPU_REGS", NULL };
    char reply[sizeof e->cpu_regs];

    e->next_cpu_poll = now() + CPU_POLL;
    if (command_io(e, cmd, reply, sizeof reply, 0, CPU_REPLY) || strncmp(reply, "OK\t", 3)) {
        e->cpu_regs[0] = 0;
        e->cpu_halted = 0;
        return;
    }
    e->cpu_halted = amiga_emulation_cpu_halted(e->cpu_regs, reply) ? e->cpu_halted + 1 : 0;
    memcpy(e->cpu_regs, reply, sizeof reply);
}

/* the hang check (params.hang_after): the signature of the writable
   directories (TEST: and the writable mounts), once a second while the job
   runs; unchanged for hang_after seconds ends the session */
static void poll_quiet(struct amiga_emulation *e)
{
    unsigned long long sig = 0, one;
    size_t i;

    e->next_quiet = now() + 1;
    /* armed by a file (params.hang_arm): the silence counts from the second the file is there */
    if (e->hang_arm && access(e->hang_arm, F_OK))
        return;
    if (amiga_emulation_tree_signature(e->real_test_dir ? e->real_test_dir : e->test_dir, &one))
        return;         /* no signature: the check does not count this second */
    sig = one;
    for (i = 0; i < e->nmounts; i++) {
        if (!e->mount_rw || !e->mount_rw[i])
            continue;
        if (amiga_emulation_tree_signature(e->mount_dirs[i], &one))
            return;
        sig = sig * 31 + one;
    }
    if (amiga_emulation_quiet_check(&e->quiet, sig, now(), e->hang_after))
        e->hung = 1;
}

/* ------------------------------------------------------- the crash check */

#define EXEC_THISTASK   0x114   /* ExecBase->ThisTask */
#define EXEC_LASTALERT  0x202   /* ExecBase->LastAlert[0..1] */
#define TC_TRAPCODE     0x32    /* struct Task: tc_TrapCode */
#define LN_TYPE         8       /* struct Node: ln_Type, ln_Name */
#define LN_NAME         10
#define NT_TASK         1
#define NT_PROCESS      13

/* one command of the crash check: no wait for the connection (the 100 ms
   loop tries again), CPU_REPLY for the answer; as command_io */
static int crash_ask(struct amiga_emulation *e, const char *const *args, char *reply, size_t len)
{
    return command_io(e, args, reply, len, 0, CPU_REPLY);
}

/* the guest's memory at addr (width 1, 2 or 4): 0, or -1 if not answered */
static int peek(struct amiga_emulation *e, unsigned long addr, int width, unsigned long *v)
{
    char a[16], w[4], reply[128];
    const char *cmd[] = { "READ_MEM", a, w, NULL };

    snprintf(a, sizeof a, "%lu", addr & 0xFFFFFFFFul);
    snprintf(w, sizeof w, "%d", width);
    return crash_ask(e, cmd, reply, sizeof reply) || amiga_emulation_parse_read_mem(reply, v) ? -1 : 0;
}

/* the name of the task at task, if it is one (ln_Type a task or a
   process), into name (printable, cut at len - 1); "" if not */
static void task_name(struct amiga_emulation *e, unsigned long task, char *name, size_t len)
{
    unsigned long type, str, c;
    size_t n = 0;

    name[0] = 0;
    if (!task || task & 1 || peek(e, task + LN_TYPE, 1, &type) || (type != NT_TASK && type != NT_PROCESS)
        || peek(e, task + LN_NAME, 4, &str) || !str)
        return;
    while (n + 1 < len && !peek(e, str + n, 1, &c) && c) {
        name[n++] = c >= 32 && c < 127 ? (char)c : '?';
    }
    name[n] = 0;
}

/* the crash's line for snapshot.log and timeout.txt */
static void crash_line(const struct crash_record *c, char *buf, size_t len)
{
    char fault[48] = "";

    if (c->has_fault_address)
        snprintf(fault, sizeof fault, ", fault address %08lX", c->fault_address);
    if (c->vector)
        snprintf(buf, len, "crash: vector %u at PC %08lX%s, task \"%s\"", c->vector, c->pc, fault, c->task);
    else
        snprintf(buf, len, "crash: alert %08lX, task \"%s\"", c->alert, c->task);
}

/* the first crash: recorded; in the mode on, the session ends after the
   grace */
static void crash_record(struct amiga_emulation *e, const struct crash_record *c)
{
    char line[160];

    e->crash = *c;
    e->crash.crashed = 1;
    crash_line(&e->crash, line, sizeof line);
    snap_log(e, "%s%s", line, e->crash_mode == CRASH_ON ? "" : " (recorded only)");
    if (e->crash_mode == CRASH_ON)
        e->crash_end = now() + e->crash_grace;
}

/* exec's alert words now: 0, -1 if not answered (the sample does not
   count) */
static int alert_words(struct amiga_emulation *e, unsigned long execbase,
                       struct amiga_emulation_alert_words *w)
{
    memset(w, 0, sizeof *w);
    if (peek(e, 0, 4, &w->zero))
        return -1;
    if (w->zero == AMIGA_EMULATION_ALERT_HELP
        && (peek(e, 0x100, 4, &w->help_alert) || peek(e, 0x104, 4, &w->help_task)))
        return -1;
    if (peek(e, execbase + EXEC_LASTALERT, 4, &w->last_alert)
        || peek(e, execbase + EXEC_LASTALERT + 4, 4, &w->last_task))
        return -1;
    return 0;
}

/* the words at the job's start: what a later alert is compared with */
static void alert_base(struct amiga_emulation *e)
{
    unsigned long eb;

    if (!peek(e, 4, 4, &eb) && eb && !(eb & 1) && !alert_words(e, eb, &e->alert_base)) {
        e->execbase = eb;
        e->have_base = 1;
    }
}

/* a new alert since the job's start: a dead end is a crash, a recoverable
   one only with end_on_alert */
static void alert_check(struct amiga_emulation *e)
{
    struct amiga_emulation_alert_words w;
    struct crash_record c = { 0 };
    unsigned long code, task;
    int k;

    if (!e->have_base || alert_words(e, e->execbase, &w))
        return;
    k = amiga_emulation_alert_check(&e->alert_base, &w, &code, &task);
    if (k == AMIGA_EMULATION_ALERT_NONE)
        return;
    if (k == AMIGA_EMULATION_ALERT_RECOVERABLE && !e->end_on_alert) {
        if (!e->told_recoverable)
            snap_log(e, "recoverable alert %08lX: no crash (end_on_alert is off)", code);
        e->told_recoverable = 1;
        return;
    }
    c.alert = code;
    task_name(e, task, c.task, sizeof c.task);
    crash_record(e, &c);
}

/* a stop at the exception vector of the job: a crash unless the task's
   own trap code takes it.  0, -1 if the exception cannot be read (the
   mode on: the session fails, no silent run without the check) */
#define STOP_TRIES 3

static int stop_check(struct amiga_emulation *e)
{
    static const char *const cmd[] = { "MONITOR", "exception", NULL };
    char reply[2048];
    struct amiga_emulation_exception x;
    struct crash_record c = { 0 };
    unsigned long eb, task = 0, trap = 0;
    int known;

    /* an answer that does not come (a busy host): the CPU stays stopped,
       the next poll asks again (at most STOP_TRIES times, then the task's
       trap code counts as not read) */
    int again = ++e->stop_tries < STOP_TRIES;

    if (crash_ask(e, cmd, reply, sizeof reply) && !*reply && again)
        return 2;
    if (amiga_emulation_parse_exception(reply, &x)) {
        snap_log(e, "crash check: MONITOR exception not understood: %s", reply);
        return e->crash_mode == CRASH_ON ? -1 : 0;
    }
    known = !peek(e, 4, 4, &eb) && !peek(e, eb + EXEC_THISTASK, 4, &task) && task
            && !peek(e, task + TC_TRAPCODE, 4, &trap);
    if (!known && again)
        return 2;
    if (!amiga_emulation_exception_untrapped(x.sr, known, trap)) {
        snap_log(e, "vector %u at PC %08lX: the program's trap code %08lX takes it", x.vector, x.pc, trap);
        return 0;
    }
    c.vector = x.vector;
    c.pc = x.pc;
    c.has_fault_address = x.has_fault_address;
    c.fault_address = x.fault_address;
    if (task)
        task_name(e, task, c.task, sizeof c.task);
    crash_record(e, &c);
    return 0;
}

/* arms the crash check in this Amiberry (PAUSE, the exception mask,
   RESUME) and writes a restore's job then: 1 armed, 0 not yet, -1 refused
   (the session fails).  A command without an answer (no connection yet, or
   Amiberry busy starting: an empty reply) is tried again in the next turn
   of the loop; only a reply of the exception mask that is not OK refuses.
   A RESUME without an answer leaves resume_pending: the next turn sends
   RESUME first. */
static int crash_arm(struct amiga_emulation *e)
{
    static const char *const pause[] = { "PAUSE", NULL }, *const resume[] = { "RESUME", NULL };
    static const char *const mask[] = { "MONITOR", "exception-mask " AMIGA_EMULATION_CRASH_MASK, NULL };
    char reply[256], why[400];
    int r;

    if (!e->resume_pending) {
        r = crash_ask(e, pause, reply, sizeof reply);
        if (r)
            return 0;           /* no answer yet (or not now): again */
        r = crash_ask(e, mask, reply, sizeof reply);
        if (r && *reply) {
            snprintf(why, sizeof why, "the crash check cannot be armed (MONITOR exception-mask: %s); it needs "
                     "Amiberry 8.5", reply);
            crash_ask(e, resume, reply, sizeof reply);
            snap_log(e, "%s", why);
            fprintf(stderr, "amiga_emulation: %s\n", why);
            return -1;
        }
        e->resume_pending = 1;
        e->mask_set = !r;
    }
    if (crash_ask(e, resume, reply, sizeof reply))
        return 0;               /* paused still: RESUME again in the next turn */
    e->resume_pending = 0;
    if (!e->mask_set)
        return 0;               /* the mask was not answered: again */
    e->armed = 1;
    if (e->job_pending) {
        /* the restored machine waits for its job: the alert words of the
           job's start first */
        alert_base(e);
        if (snap_write_job(e)) {
            snap_log(e, "cannot write SNAP:job.script");
            return -1;
        }
        e->job_pending = 0;
    }
    return 1;
}

/* the crash check's poll (once a second, also before the job's start: a
   stop then is the system's and goes on): 1 if the CPU was stopped (the
   halt check does not count this second), 0, -1 the session fails */
static int crash_poll(struct amiga_emulation *e)
{
    static const char *const status[] = { "DEBUG_STATUS", NULL }, *const go[] = { "DEBUG_CONTINUE", NULL };
    char reply[512];
    unsigned vector;
    int k, r = 0;

    e->next_crash_poll = now() + CPU_POLL;
    if (crash_ask(e, status, reply, sizeof reply) < 0)
        return 0;
    k = amiga_emulation_debug_status(reply, &vector, NULL);
    if (k < 0) {
        if (!e->told_status)
            snap_log(e, "crash check: DEBUG_STATUS not understood: %s", reply);
        e->told_status = 1;
        return 0;
    }
    if (k) {
        /* an alert first: a dead-end alert of Kickstart 1.3 and 2.04 resets
           the machine, whose boot stops at its CPU detection (vector 4) */
        if (e->job_started && !e->crash.crashed)
            alert_check(e);
        if (k == 1 && e->job_started && !e->crash.crashed)
            r = stop_check(e);
        if (r == 2)
            return 1;           /* asked again in the next poll, the CPU held */
        e->stop_tries = 0;
        /* after the first crash the machine runs on as without the check:
           the mask cleared while the debugger holds the CPU */
        if (e->crash.crashed && !e->disarmed) {
            static const char *const off[] = { "MONITOR", "exception-mask 0", NULL };
            char rep[256];

            if (crash_ask(e, off, rep, sizeof rep))
                snap_log(e, "crash check: the exception mask not cleared: %s", rep);
            else
                e->disarmed = 1;
        }
        if (crash_ask(e, go, reply, sizeof reply) > 0)
            snap_log(e, "crash check: DEBUG_CONTINUE: %s", reply);
        e->stops++;
        return r < 0 ? -1 : 1;
    }
    if (e->job_started && !e->crash.crashed)
        alert_check(e);
    return 0;
}

/* the session in the supervisor, from Amiberry's first start to its end:
   waits for TEST:run.done, saves and restores (snapshot mode), the time
   limit, the screenshots */
static void supervise(struct amiga_emulation *e)
{
    char *done = str_printf("%s/%s", e->test_dir, DONE_FILE);
    char *started_path = str_printf("%s/" STARTED_FILE, e->test_dir);
    double quit_until = 0;

    if (!done || !started_path) {
        free(done);
        done = NULL;
        stop_group(e);
        e->status = AMIGA_EMULATION_FAILED;
    }
    while (done) {
        if (stop_asked) {
            if (e->snap != SNAP_OFF)
                snap_log(e, "stopped (amiga_emulation_free)");
            stop_group(e);
            e->status = AMIGA_EMULATION_FAILED;
            break;
        }
        if (e->snap == SNAP_RESTORING) {
            char *started = str_printf("%s/" SNAP_STARTED, e->ctl_dir);
            char *ready = str_printf("%s/" SNAP_READY, e->ctl_dir);
            int ok = started && file_exists(started);
            /* SNAP:ready comes from the prologue of a boot: Amiberry did
               not load the state (a restored one waits for the job
               behind that point) */
            int booted = !ok && ready && file_exists(ready);

            free(ready);
            if (ok) {
                e->snap = SNAP_RUNNING;
                snap_log(e, "job started");
                if (!e->saves)
                    amiga_emulation_snapshot_no_start(e->snap_path, 1);
            } else if (booted || reaped(e) || now() > e->restore_until) {
                /* Amiberry ended or booted instead: the snapshot does not
                   work, dropped.  No start in time: a state of this
                   session's is saved again (at most
                   AMIGA_EMULATION_SNAP_SAVES in all), an older one is kept
                   the first time (on a busy host a good restore can take
                   that long; the next session tries it again) and removed
                   the second.  Else the session as without snapshot. */
                char err[256];
                int ended = !booted && e->exited && now() <= e->restore_until;
                int again = !booted && !ended && e->saves && e->saves < AMIGA_EMULATION_SNAP_SAVES;
                const char *what = booted || ended ? "dropped"
                                   : e->saves ? "removed"
                                   : amiga_emulation_snapshot_no_start(e->snap_path, 0) > 0
                                       ? "removed (no start twice)" : "kept";

                stop_group(e);
                snap_log(e, "restore failed (%s)%s: %s, %s",
                         booted ? "Amiberry booted" : ended ? "Amiberry ended" : "no start",
                         started && file_exists(started) ? ", the job had just started" : "",
                         what, again ? "save again" : "boot cold");
                free(started);
                if (booted || ended || e->saves)
                    unlink(e->snap_path);
                e->job_pending = 0;
                if (again && !snap_dirs(e, 1) && !snap_prepare(e)) {
                    /* booted as the first time, to SNAP:ready and the save */
                    e->snap = SNAP_CREATING;
                    e->ready_at = 0;
                    if (launch(e, NULL, err, sizeof err)) {
                        e->status = AMIGA_EMULATION_FAILED;
                        break;
                    }
                    continue;
                }
                set_use(e, AMIGA_EMULATION_SNAP_FALLBACK);
                if (snap_off(e) || launch(e, NULL, err, sizeof err)) {
                    e->status = AMIGA_EMULATION_FAILED;
                    break;
                }
                continue;
            }
            free(started);
        }
        if (e->snap == SNAP_STARTING) {
            /* no snapshot: the booted machine runs the job (the time limit
               ends a boot that never gets there) */
            char *started = str_printf("%s/" SNAP_STARTED, e->ctl_dir);

            if (started && file_exists(started)) {
                e->snap = SNAP_RUNNING;
                snap_log(e, "job started");
            }
            free(started);
        }
        if (e->snap == SNAP_CREATING) {
            char *ready = str_printf("%s/" SNAP_READY, e->ctl_dir);

            if (!e->ready_at && ready && file_exists(ready))
                e->ready_at = now() + SNAP_SAVE_DELAY;
            free(ready);
            if (e->ready_at && now() >= e->ready_at && !reaped(e)) {
                /* saved, then restored as every later session (this
                   one had the slot's empty directories) */
                char err[256];
                int saved = snap_save(e);

                stop_group(e);
                /* the job of the restore: once the crash check is armed */
                e->job_pending = e->crash_mode != CRASH_OFF;
                if (saved && !snap_dirs(e, 0) && !snap_prepare(e) && (e->job_pending || !snap_write_job(e))) {
                    e->snap = SNAP_RESTORING;
                    e->restore_until = now() + restore_grace();
                    snap_log(e, "restore %s", e->snap_path);
                    if (launch(e, e->snap_path, err, sizeof err)) {
                        e->status = AMIGA_EMULATION_FAILED;
                        break;
                    }
                } else {
                    snap_log(e, "boot cold");
                    e->job_pending = 0;
                    set_use(e, AMIGA_EMULATION_SNAP_FALLBACK);
                    if (snap_off(e) || launch(e, NULL, err, sizeof err)) {
                        e->status = AMIGA_EMULATION_FAILED;
                        break;
                    }
                }
                continue;
            }
        }
        /* the crash check: armed as soon as Amiberry answers (not in the
           first-save boot); the job's start (SNAP:started, or
           TEST:run.started without SNAP:) */
        if (e->crash_mode != CRASH_OFF && !e->armed && e->snap != SNAP_CREATING && !quit_until
            && !e->exited && crash_arm(e) < 0) {
            stop_group(e);
            e->status = AMIGA_EMULATION_FAILED;
            break;
        }
        if (e->crash_mode != CRASH_OFF && !e->job_started
            && (e->snap == SNAP_RUNNING || (e->snap == SNAP_OFF && file_exists(started_path)))) {
            e->job_started = 1;
            if (!e->have_base)
                alert_base(e);
        }
        if (reaped(e)) {
            e->status = file_exists(done) ? AMIGA_EMULATION_DONE : AMIGA_EMULATION_EXITED;
            break;
        }
        if (e->snap != SNAP_OFF && file_exists(done)) {
            /* the results are on the host, the state is not needed */
            snap_log(e, "done");
            stop_group_for(e, DONE_GRACE);
            e->status = AMIGA_EMULATION_DONE;
            break;
        }
        if (!quit_until && file_exists(done)) {
            static const char *const quit[] = { "QUIT", NULL };
            char reply[64];

            command_wait(e, quit, reply, sizeof reply, 5);
            quit_until = now() + QUIT_GRACE;
        }
        if (quit_until && now() > quit_until) {
            stop_group_for(e, DONE_GRACE);
            e->status = AMIGA_EMULATION_DONE;
            break;
        }
        if (e->shots && !quit_until && now() >= e->next_shot) {
            char *png = str_printf("%s/shots/%04u.png", e->work_dir, ++e->nshots);
            const char *shot[] = { "SCREENSHOT", png, NULL };
            char reply[256];

            if (png)
                command_wait(e, shot, reply, sizeof reply, 2);
            free(png);
            e->next_shot = now() + e->shots;
        }
        /* the crash check, once a second (a stop let go on: the halt check
           does not count this second) */
        if (e->crash_mode != CRASH_OFF && e->armed && !quit_until && now() >= e->next_crash_poll) {
            int stop = crash_poll(e);

            if (stop < 0) {
                stop_group(e);
                e->status = AMIGA_EMULATION_FAILED;
                break;
            }
            if (stop)
                e->next_cpu_poll = now() + CPU_POLL;
        }
        /* the CPU, while the job runs (not while a snapshot is made or
           restored) */
        if (!quit_until && (e->snap == SNAP_OFF || e->snap == SNAP_RUNNING)
            && now() >= e->next_cpu_poll && !e->resume_pending)
            poll_cpu(e);
        /* the hang check, only for a job that started (snapshot mode: the cold boot is silent) */
        if (!quit_until && e->hang_after && e->snap == SNAP_RUNNING && now() >= e->next_quiet)
            poll_quiet(e);
        if (!quit_until && (now() > e->deadline || e->cpu_halted + 1 >= AMIGA_EMULATION_HALT_SAMPLES || e->hung
                            || (e->crash_end && now() >= e->crash_end))) {
            char *png = str_printf("%s/timeout.png", e->work_dir);
            const char *shot[] = { "SCREENSHOT", png, NULL };
            char reply[256];
            int answered;

            /* a hang: the machine stops where it is, so that the job's files stay as they
               are while the screenshot and the report are made (a rebooted machine would
               start the job again); the same after a crash (and its state may be saved only
               while the debugger does not hold the CPU) */
            if (e->hung || e->crash_end) {
                static const char *const pause[] = { "PAUSE", NULL };

                command_wait(e, pause, reply, sizeof reply, 2);
            }
            /* a crash before the limit, the hang or the halt: crash */
            e->status = e->crash_end ? AMIGA_EMULATION_CRASH
                        : e->cpu_halted + 1 >= AMIGA_EMULATION_HALT_SAMPLES ? AMIGA_EMULATION_HALT
                        : AMIGA_EMULATION_TIMEOUT;
            answered = png && !command_wait(e, shot, reply, sizeof reply, 2);
            free(png);
            if (e->status == AMIGA_EMULATION_HALT && e->snap != SNAP_OFF)
                snap_log(e, "CPU halted");
            if (e->timeout_state)
                timeout_report(e, answered);
            stop_group(e);
            break;
        }
        sleep_ms(100);
    }
    free(done);
    free(started_path);
    if (e->stops)
        snap_log(e, "crash check: %u stop%s let go on", e->stops, e->stops == 1 ? "" : "s");
    stop_group(e);
    if (e->slot_dir)
        snap_finish(e);
}

/* closes the descriptors from 3 on but keep (its own slot, -1: none): the
   supervisor must not keep the caller's files open (the locks of its
   other sessions' slots, sockets) */
static void close_fds(int keep)
{
    long max, fd;

#if defined(__linux__) && defined(SYS_close_range)
    if (keep < 3) {
        if (!syscall(SYS_close_range, 3u, ~0u, 0u))
            return;
    } else if ((keep == 3 || !syscall(SYS_close_range, 3u, (unsigned)keep - 1, 0u))
               && !syscall(SYS_close_range, (unsigned)keep + 1, ~0u, 0u)) {
        return;
    }
#endif
    max = sysconf(_SC_OPEN_MAX);
    if (max < 0 || max > 65536)
        max = 65536;
    for (fd = 3; fd < max; fd++)
        if (fd != keep)
            close((int)fd);
}

int amiga_emulation_version_check(const char *prog, char *why, size_t len)
{
    char line[160];
    unsigned major, minor;
    size_t n = 0;
    int fds[2], st = -1;
    pid_t pid;

    line[0] = 0;
    if (pipe(fds)) {
        snprintf(why, len, "pipe: %s", strerror(errno));
        return -1;
    }
    pid = fork();
    if (pid == 0) {
        int null = open("/dev/null", O_RDWR);

        dup2(null, 0);
        dup2(fds[1], 1);
        dup2(null, 2);
        close(fds[0]);
        if (fds[1] > 2)
            close(fds[1]);
        execlp(prog, prog, "--version", (char *)NULL);
        _exit(127);
    }
    close(fds[1]);
    while (pid > 0) {
        char buf[256];
        ssize_t got = read(fds[0], buf, sizeof buf);

        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        for (ssize_t i = 0; i < got && n + 1 < sizeof line; i++)
            line[n++] = buf[i];
        line[n] = 0;
    }
    close(fds[0]);
    while (pid > 0 && waitpid(pid, &st, 0) < 0 && errno == EINTR)
        ;
    line[strcspn(line, "\r\n")] = 0;
    if (pid < 0 || !WIFEXITED(st) || WEXITSTATUS(st)
        || sscanf(line, "Amiberry %u.%u", &major, &minor) != 2) {
        snprintf(why, len, "Amiberry's version is unreadable (%s --version: \"%s\"); the tests need "
                 "Amiberry " AMIGA_EMULATION_AMIBERRY_MIN " or later", prog, line);
        return -1;
    }
    if (major < AMIGA_EMULATION_AMIBERRY_MIN_MAJOR
        || (major == AMIGA_EMULATION_AMIBERRY_MIN_MAJOR && minor < AMIGA_EMULATION_AMIBERRY_MIN_MINOR)) {
        snprintf(why, len, "%s is too old; the tests need Amiberry " AMIGA_EMULATION_AMIBERRY_MIN
                 " or later", line);
        return -1;
    }
    return 0;
}

/* the supervisor's process: starts Amiberry and drives the session to its
   end, whenever the caller joins it */
[[noreturn]] static void supervisor(struct amiga_emulation *e, const char *statefile)
{
    struct sigaction sa;
    sigset_t none;
    char err[400];

#ifdef __linux__
    /* it dies with the caller (Amiberry dies with it, see child) */
    if (prctl(PR_SET_PDEATHSIG, SIGKILL) || getppid() != e->parent)
        _exit(126);
#endif
    /* the slot stays locked while the supervisor lives: the caller closes
       its copy of the descriptor (one open file description, one lock),
       so the slot is free again when the session has ended, not when the
       caller joins it; the descriptor is O_CLOEXEC, Amiberry does not
       inherit it */
    close_fds(e->slot);
    e->parent = getpid();
    memset(&sa, 0, sizeof sa);
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = on_term;
    sigaction(SIGTERM, &sa, NULL);
    sa.sa_handler = SIG_IGN;    /* a write to a socket Amiberry has closed */
    sigaction(SIGPIPE, &sa, NULL);
    sa.sa_handler = SIG_DFL;    /* waitpid for Amiberry */
    sigaction(SIGCHLD, &sa, NULL);
    sigemptyset(&none);
    sigprocmask(SIG_SETMASK, &none, NULL);
    if (e->check_version && !statefile && amiga_emulation_version_check(e->amiberry, err, sizeof err)) {
        fprintf(stderr, "amiga_emulation: %s\n", err);
        snap_log(e, "%s", err);
        if (e->slot_dir)
            snap_finish(e);
        e->status = AMIGA_EMULATION_FAILED;
    } else if (launch(e, statefile, err, sizeof err)) {
        snap_log(e, "cannot start Amiberry: %s", err);
        if (e->slot_dir)
            snap_finish(e);
        e->status = AMIGA_EMULATION_FAILED;
    } else {
        supervise(e);
    }
    atomic_store(&e->sh->pgid, 0);
    atomic_store(&e->sh->status, (int)e->status);
    atomic_store(&e->sh->snap_use, (int)e->snap_use);
    atomic_store(&e->sh->hung, e->hung);
    e->sh->crash = e->crash;
    atomic_store(&e->sh->end, to_us(now()));
    atomic_store(&e->sh->finished, 1);
    _exit(0);
}

/* the shared state and the supervisor (amiga_emulation.h, "Every session
   has a supervisor") */
static int start_supervisor(struct amiga_emulation *e, const char *statefile, char *err,
                            size_t errlen)
{
    void *m = mmap(NULL, sizeof *e->sh, PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    pid_t pid;

    if (m == MAP_FAILED) {
        set_err(err, errlen, "mmap: %s", strerror(errno));
        return -1;
    }
    e->sh = m;
    atomic_init(&e->sh->finished, 0);
    atomic_init(&e->sh->status, (int)AMIGA_EMULATION_FAILED);
    atomic_init(&e->sh->snap_use, (int)e->snap_use);
    atomic_init(&e->sh->hung, 0);
    atomic_init(&e->sh->pgid, 0);
    atomic_init(&e->sh->launched, 0);
    atomic_init(&e->sh->end, 0);
    pid = fork();
    if (pid < 0) {
        set_err(err, errlen, "fork: %s", strerror(errno));
        return -1;
    }
    if (pid == 0)
        supervisor(e, statefile);
    e->sup = pid;
    /* from here on the supervisor holds the slot (see supervisor) */
    if (e->slot >= 0) {
        close(e->slot);
        e->slot = -1;
    }
    return 0;
}

/* the caller, when the supervisor has ended without finishing the session
   (killed): the slot again, to clean up its directories.  1 = locked (in
   *fd, -1 without a slot lock file); 0: another session has the slot by
   now and has its directories. */
static int slot_again(struct amiga_emulation *e, int *fd)
{
    *fd = -1;
    /* still held (no supervisor started), or no lock file */
    if (e->slot >= 0 || !e->slot_lock)
        return 1;
    *fd = open(e->slot_lock, O_RDWR | O_CLOEXEC);
    if (*fd >= 0 && !flock(*fd, LOCK_EX | LOCK_NB))
        return 1;
    if (*fd >= 0)
        close(*fd);
    *fd = -1;
    return 0;
}

/* the caller, after the supervisor has ended: the result; if it did not
   end the session itself (killed), its Amiberry and the slot's
   directories (if the slot is still free, slot_again) */
static void collect(struct amiga_emulation *e)
{
    if (atomic_load(&e->sh->finished)) {
        e->status = (enum amiga_emulation_status)atomic_load(&e->sh->status);
        e->end_at = from_us(atomic_load(&e->sh->end));
        e->snap = SNAP_OFF;     /* snap_finish done */
    } else {
        int pg = atomic_load(&e->sh->pgid), fd;

        if (pg > 0)
            kill(-pg, SIGKILL);
        if (!slot_again(e, &fd)) {
            /* the slot's directories are not ours any more */
            free(e->slot_dir);
            e->slot_dir = NULL;
        }
        if (e->slot_dir)
            snap_finish(e);
        if (fd >= 0)
            close(fd);
        e->status = AMIGA_EMULATION_FAILED;
        e->end_at = now();
    }
    e->snap_use = (enum amiga_emulation_snapshot_use)atomic_load(&e->sh->snap_use);
}

int amiga_emulation_finished(struct amiga_emulation *e)
{
    return !e || e->joined || e->sup <= 0 || reaped(e);
}

int amiga_emulation_wait_any(struct amiga_emulation *const *e, size_t n, unsigned ms)
{
    double until = now() + ms / 1e3, left;

    for (;;) {
        for (size_t i = 0; i < n; i++)
            if (e[i] && amiga_emulation_finished(e[i]))
                return (int)i;
        left = until - now();
        if (left <= 0)
            return -1;
        sleep_ms(left < WAIT_ANY_STEP / 1e3 ? (long)(left * 1e3) + 1 : WAIT_ANY_STEP);
    }
}

enum amiga_emulation_status amiga_emulation_join(struct amiga_emulation *e)
{
    if (e->joined)
        return e->status;
    if (e->sup > 0) {
        while (!e->sup_reaped && waitpid(e->sup, NULL, 0) < 0 && errno == EINTR)
            ;
        e->sup_reaped = 1;
        collect(e);
    }
    e->joined = 1;
    if (coverage_dir() && e->test_dir) {
        char err[512];

        if (amiga_emulation_cov_collect(e->test_dir, coverage_dir(), err, sizeof err) < 0)
            fprintf(stderr, "amiga_emulation: coverage: %s\n", err);
    }
    return e->status;
}

void amiga_emulation_get_stats(const struct amiga_emulation *e, struct amiga_emulation_stats *s)
{
    double end = e->joined ? e->end_at
                 : e->sh && atomic_load(&e->sh->finished) ? from_us(atomic_load(&e->sh->end))
                 : now();
    long long launched = e->sh ? atomic_load(&e->sh->launched) : 0;

    s->wait = e->slot_got > e->slot_from ? e->slot_got - e->slot_from : 0;
    s->session = e->slot_got ? end - e->slot_got : 0;
    /* the time limit counts from the last (re)start of Amiberry */
    s->timed = launched ? end - from_us(launched) : 0;
    if (s->timed < 0)
        s->timed = 0;
    s->timeout = e->timeout;
    s->machine = e->machine ? e->machine : "a1200";
    s->snapshot = e->sh ? (enum amiga_emulation_snapshot_use)atomic_load(&e->sh->snap_use)
                        : e->snap_use;
    s->status = e->joined ? e->status : AMIGA_EMULATION_FAILED;
    s->hung = e->sh ? atomic_load(&e->sh->hung) != 0 : e->hung;
    /* the record: once the supervisor has ended */
    {
        const struct crash_record *c = e->sh && atomic_load(&e->sh->finished) ? &e->sh->crash : NULL;

        s->crashed = c && c->crashed;
        s->vector = s->crashed ? c->vector : 0;
        s->alert = s->crashed ? c->alert : 0;
        s->pc = s->crashed ? c->pc : 0;
        s->has_fault_address = s->crashed && c->has_fault_address;
        s->fault_address = s->has_fault_address ? c->fault_address : 0;
        snprintf(s->task, sizeof s->task, "%s", s->crashed ? c->task : "");
    }
}

const char *amiga_emulation_snapshot_use_name(enum amiga_emulation_snapshot_use u)
{
    switch (u) {
    case AMIGA_EMULATION_SNAP_RESTORED: return "restored";
    case AMIGA_EMULATION_SNAP_FIRST_SAVE: return "first-save";
    case AMIGA_EMULATION_SNAP_FALLBACK: return "fallback";
    case AMIGA_EMULATION_SNAP_SINGLE: return "single";
    default: return "cold";
    }
}

void amiga_emulation_free(struct amiga_emulation *e)
{
    if (!e)
        return;
    if (e->sup > 0 && !e->sup_reaped) {
        /* not joined: the supervisor stops the session (bounded, then
           killed; collect ends its Amiberry then) */
        double until = now() + SUP_STOP_GRACE;

        kill(e->sup, SIGTERM);
        while (!sup_ended(e) && now() < until)
            sleep_ms(50);
        if (!e->sup_reaped) {
            kill(e->sup, SIGKILL);
            while (waitpid(e->sup, NULL, 0) < 0 && errno == EINTR)
                ;
            e->sup_reaped = 1;
        }
    }
    if (e->sh && !e->joined)
        collect(e);
    if (e->snap != SNAP_OFF)
        snap_finish(e);
    if (e->slot >= 0)
        close(e->slot);
    if (e->counted)
        active_runs--;
    rm_tree(e->runtime_dir);
    if (e->own_work_dir)
        rm_tree(e->work_dir);
    free(e->work_dir);
    free(e->hang_arm);
    free(e->test_dir);
    free(e->slot_dir);
    free(e->slot_lock);
    free(e->machine);
    free(e->ctl_dir);
    free(e->snap_path);
    free(e->job);
    free(e->cold_job);
    free(e->cold_cfg);
    free(e->real_test_dir);
    for (size_t i = 0; e->mount_dirs && i < e->nmounts; i++)
        free(e->mount_dirs[i]);
    free(e->mount_dirs);
    free(e->mount_rw);
    free(e->runtime_dir);
    free(e->home_dir);
    free(e->socket_path);
    if (e->sh)
        munmap(e->sh, sizeof *e->sh);
    free(e);
}
