/*
 * volamos.c - compiles under volamos on the host, see volamos.h.
 */
#define _POSIX_C_SOURCE 200809L
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdarg.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include "amiga_emulation.h"
#include "volamos.h"

extern char **environ;

int volamos_version_parse(const char *text, unsigned v[3])
{
    const char *end = text ? text + strcspn(text, "\n") : NULL;

    for (const char *s = text; s && s < end; s++) {
        const char *q = s;
        unsigned part[3];
        int k;

        if (*s < '0' || *s > '9' || (s > text && ((s[-1] >= '0' && s[-1] <= '9') || s[-1] == '.')))
            continue;
        for (k = 0; k < 3; k++) {
            unsigned long n = 0;
            const char *d = q;

            while (q < end && *q >= '0' && *q <= '9' && n <= 99999)
                n = n * 10 + (unsigned)(*q++ - '0');
            if (q == d || n > 99999)
                break;
            part[k] = (unsigned)n;
            if (k < 2) {
                if (q >= end || *q != '.')
                    break;
                q++;
            }
        }
        if (k == 3) {
            memcpy(v, part, sizeof part);
            return 0;
        }
    }
    return -1;
}

int volamos_version_ok(const unsigned v[3])
{
    static const unsigned min[3] = { VOLAMOS_VERSION_MIN_MAJOR, VOLAMOS_VERSION_MIN_MINOR,
                                     VOLAMOS_VERSION_MIN_PATCH };

    for (int i = 0; i < 3; i++)
        if (v[i] != min[i])
            return v[i] > min[i];
    return 1;
}

/* the executable NAME in the directories of path; 0 = found (into out) */
static int find_in(const char *path, const char *name, char *out, size_t len)
{
    const char *s = path;

    while (s && *s) {
        const char *e = strchr(s, ':');
        size_t n = e ? (size_t)(e - s) : strlen(s);
        struct stat st;

        /* an empty entry is the current directory */
        if ((size_t)snprintf(out, len, "%.*s%s%s", (int)n, n ? s : ".", "/", name) < len && !stat(out, &st)
            && S_ISREG(st.st_mode) && !access(out, X_OK))
            return 0;
        s = e ? e + 1 : NULL;
    }
    return -1;
}

/* the first line of `prog --version` into buf (len > 1); 0 = read */
static int version_line(const char *prog, char *buf, size_t len)
{
    char *argv[] = { (char *)prog, (char *)"--version", NULL };
    posix_spawn_file_actions_t fa;
    int fds[2], st;
    size_t n = 0;
    pid_t pid;

    buf[0] = 0;
    if (pipe(fds))
        return -1;
    if (posix_spawn_file_actions_init(&fa)) {
        close(fds[0]);
        close(fds[1]);
        return -1;
    }
    posix_spawn_file_actions_addclose(&fa, fds[0]);
    posix_spawn_file_actions_adddup2(&fa, fds[1], 1);
    posix_spawn_file_actions_addclose(&fa, fds[1]);
    posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 2, "/dev/null", O_WRONLY, 0);
    st = posix_spawn(&pid, prog, &fa, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    close(fds[1]);
    if (st) {
        close(fds[0]);
        return -1;
    }
    for (;;) {
        char tmp[256];
        ssize_t got = read(fds[0], tmp, sizeof tmp);

        if (got < 0 && errno == EINTR)
            continue;
        if (got <= 0)
            break;
        for (ssize_t i = 0; i < got && n + 1 < len; i++)
            buf[n++] = tmp[i];
    }
    close(fds[0]);
    buf[n] = 0;
    buf[strcspn(buf, "\n")] = 0;
    while (waitpid(pid, &st, 0) < 0)
        if (errno != EINTR)
            return -1;
    return WIFEXITED(st) && !WEXITSTATUS(st) ? 0 : -1;
}

#ifndef VOLAMOS_LIBS_DIR
#define VOLAMOS_LIBS_DIR ""
#endif

void volamos_check(struct volamos_probe *p, const char *path_env, const char *libs_dir)
{
    const char *sw = getenv(VOLAMOS_ENV), *path = path_env ? path_env : getenv("PATH");
    char line[200];
    unsigned v[3];

    memset(p, 0, sizeof *p);
    if (sw && !strcmp(sw, "0")) {
        snprintf(p->why, sizeof p->why, VOLAMOS_ENV "=0");
        return;
    }
    if (!path || find_in(path, "volamos", p->path, sizeof p->path)) {
        p->path[0] = 0;
        snprintf(p->why, sizeof p->why, "no volamos in PATH");
        return;
    }
    if (version_line(p->path, line, sizeof line)) {
        snprintf(p->why, sizeof p->why, "volamos version unreadable: %.200s --version failed", p->path);
        return;
    }
    if (volamos_version_parse(line, v)) {
        snprintf(p->why, sizeof p->why, "volamos version unreadable: \"%.150s\"", line);
        return;
    }
    snprintf(p->version, sizeof p->version, "%u.%u.%u", v[0], v[1], v[2]);
    if (!volamos_version_ok(v)) {
        snprintf(p->why, sizeof p->why, "volamos %s below " VOLAMOS_VERSION_MIN, p->version);
        return;
    }
    if (!libs_dir)
        libs_dir = VOLAMOS_LIBS_DIR;
    {
        struct stat st;
        char lib[1100];

        if (!*libs_dir || (size_t)snprintf(lib, sizeof lib, "%s/" VOLAMOS_MATHFFP, libs_dir) >= sizeof lib
            || strlen(libs_dir) >= sizeof p->libs_dir || stat(lib, &st) || !S_ISREG(st.st_mode)) {
            snprintf(p->why, sizeof p->why, "no " VOLAMOS_MATHFFP " of the port in %.200s (tools/mathffplib)",
                     *libs_dir ? libs_dir : "(no m68k build)");
            return;
        }
        strcpy(p->libs_dir, libs_dir);
    }
    p->usable = 1;
}

const struct volamos_probe *volamos_available(void)
{
    static struct volamos_probe p;
    static int done;

    if (!done) {
        volamos_check(&p, NULL, NULL);
        done = 1;
    }
    return &p;
}

void volamos_argv_free(char **argv)
{
    for (size_t i = 0; argv && argv[i]; i++)
        free(argv[i]);
    free(argv);
}

/* appends a copy of s to v[*n] */
static int add(char **v, size_t *n, const char *s)
{
    if (!(v[*n] = strdup(s)))
        return -1;
    ++*n;
    return 0;
}

char **volamos_argv(const struct volamos_call *c)
{
    size_t max = 20 + 2 * c->nassigns + c->nargs, n = 0;
    char **v = calloc(max, sizeof *v), num[32], *vol;
    int bad = !v;

    if (bad)
        return NULL;
    vol = malloc(strlen(c->volume) + strlen(c->volume_dir) + 2);
    if (!vol) {
        free(v);
        return NULL;
    }
    sprintf(vol, "%s:%s", c->volume, c->volume_dir);
    bad |= add(v, &n, c->volamos) || add(v, &n, "--no-config") || add(v, &n, "--volumes-dir")
           || add(v, &n, c->sys_dir);
    if (!bad && c->libs_dir)
        bad |= add(v, &n, "--libs-dir") || add(v, &n, c->libs_dir);
    bad |= bad || add(v, &n, "-V") || add(v, &n, vol);
    if (!bad && c->test_dir) {
        char *tv = malloc(strlen(c->test_dir) + sizeof "TEST:");

        bad |= !tv;
        if (tv) {
            sprintf(tv, "TEST:%s", c->test_dir);
            bad |= add(v, &n, "-V") || add(v, &n, tv);
            free(tv);
        }
    }
    for (size_t i = 0; !bad && i < c->nassigns; i++)
        bad |= add(v, &n, "-a") || add(v, &n, c->assigns[i]);
    if (!bad && c->cwd)
        bad |= add(v, &n, "--cwd") || add(v, &n, c->cwd);
    snprintf(num, sizeof num, "%u", c->stack);
    bad |= bad || add(v, &n, "--stack") || add(v, &n, num);
    snprintf(num, sizeof num, "%u", c->timeout);
    bad |= bad || add(v, &n, "--timeout") || add(v, &n, num) || add(v, &n, c->program);
    for (size_t i = 0; !bad && i < c->nargs; i++)
        bad |= add(v, &n, c->args[i]);
    free(vol);
    if (bad) {
        volamos_argv_free(v);
        return NULL;
    }
    return v;
}

static double since(const struct timespec *t0)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)(t.tv_sec - t0->tv_sec) + (double)(t.tv_nsec - t0->tv_nsec) / 1e9;
}

__attribute__((format(printf, 2, 3)))
static void failed(struct volamos_result *r, const char *fmt, ...)
{
    va_list ap;

    r->end = VOLAMOS_FAILED;
    r->rc = 0;
    va_start(ap, fmt);
    vsnprintf(r->why, sizeof r->why, fmt, ap);
    va_end(ap);
}

int volamos_start(const struct volamos_call *c, struct volamos_proc *p, struct volamos_result *r)
{
    char **argv = volamos_argv(c);
    posix_spawn_file_actions_t fa;
    int e;

    memset(p, 0, sizeof *p);
    memset(r, 0, sizeof *r);
    if (!argv || !(p->out = strdup(c->out))) {
        volamos_argv_free(argv);
        failed(r, "cannot start: out of memory");
        return -1;
    }
    if (posix_spawn_file_actions_init(&fa)) {
        volamos_argv_free(argv);
        free(p->out);
        p->out = NULL;
        failed(r, "cannot start: out of memory");
        return -1;
    }
    posix_spawn_file_actions_addopen(&fa, 0, "/dev/null", O_RDONLY, 0);
    posix_spawn_file_actions_addopen(&fa, 1, c->out, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    posix_spawn_file_actions_addopen(&fa, 2, c->log, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    clock_gettime(CLOCK_MONOTONIC, &p->t0);
    p->timeout = c->timeout;
    p->host_limit = c->host_limit && c->host_limit < c->timeout ? c->host_limit : 0;
    e = posix_spawn(&p->pid, c->volamos, &fa, NULL, argv, environ);
    posix_spawn_file_actions_destroy(&fa);
    volamos_argv_free(argv);
    if (e) {
        p->pid = 0;
        free(p->out);
        p->out = NULL;
        failed(r, "cannot start: %s", strerror(e));
        return -1;
    }
    return 0;
}

int volamos_poll(struct volamos_proc *p, int wait, struct volamos_result *r)
{
    int st, code;
    pid_t got;

    for (;;) {
        got = waitpid(p->pid, &st, WNOHANG);
        if (got < 0 && errno == EINTR)
            continue;
        if (got == 0 && p->host_limit && since(&p->t0) > (double)p->host_limit) {
            /* the caller's own limit: the emulator is faster for this compile */
            kill(p->pid, SIGKILL);
            while (waitpid(p->pid, &st, 0) < 0 && errno == EINTR)
                ;
            memset(r, 0, sizeof *r);
            r->seconds = since(&p->t0);
            r->end = VOLAMOS_SLOW;
            snprintf(r->why, sizeof r->why, "longer than the host limit of %u s", p->host_limit);
            break;
        }
        if (got == 0 && since(&p->t0) > (double)p->timeout + VOLAMOS_KILL_GRACE) {
            /* volamos ends itself at --timeout; one that does not is killed */
            kill(p->pid, SIGKILL);
            while (waitpid(p->pid, &st, 0) < 0 && errno == EINTR)
                ;
            memset(r, 0, sizeof *r);
            r->seconds = since(&p->t0);
            failed(r, "no end %d s after the time limit", VOLAMOS_KILL_GRACE);
            break;
        }
        if (got == 0) {
            struct timespec ts = { 0, 10 * 1000000L };

            if (!wait)
                return 0;
            nanosleep(&ts, NULL);
            continue;
        }
        memset(r, 0, sizeof *r);
        r->seconds = since(&p->t0);
        if (got < 0) {
            failed(r, "cannot wait: %s", strerror(errno));
            break;
        }
        if (WIFSIGNALED(st)) {
            failed(r, "signal %d", WTERMSIG(st));
            break;
        }
        code = WEXITSTATUS(st);
        if (code == VOLAMOS_EXIT_FAILED) {
            failed(r, "exit %d", code);
            break;
        }
        if (code == VOLAMOS_EXIT_TIMEOUT) {
            r->end = VOLAMOS_TIMEOUT;
            break;
        }
        r->end = VOLAMOS_DONE;
        r->rc = code;
        /* as the session script's Echo "rc=$RC" >>OUT */
        {
            FILE *f = fopen(p->out, "a");

            if (!f || fprintf(f, "rc=%d\n", code) < 0) {
                if (f)
                    fclose(f);
                failed(r, "cannot append rc= to %s", p->out);
                break;
            }
            if (fclose(f))
                failed(r, "cannot append rc= to %s", p->out);
        }
        break;
    }
    free(p->out);
    p->out = NULL;
    p->pid = 0;
    return 1;
}

void volamos_run(const struct volamos_call *c, struct volamos_result *r)
{
    struct volamos_proc p;

    if (volamos_start(c, &p, r))
        return;
    volamos_poll(&p, 1, r);
}

const char *volamos_end_name(enum volamos_end e)
{
    return e == VOLAMOS_DONE ? "done" : e == VOLAMOS_TIMEOUT ? "timeout" : e == VOLAMOS_SLOW ? "slow" : "failed";
}

/* ------------------------------------------------------------ host slots */

char *volamos_slot_dir(void)
{
    const char *xdg = getenv("XDG_RUNTIME_DIR");
    size_t n = (xdg && *xdg ? strlen(xdg) : 0) + 64;
    char *d = malloc(n);

    if (!d)
        return NULL;
    if (xdg && *xdg)
        snprintf(d, n, "%s/volamos-slots", xdg);
    else
        snprintf(d, n, "/tmp/volamos-slots-%u", (unsigned)getuid());
    return d;
}

unsigned volamos_slot_max(const char *dir)
{
    const char *env = getenv(VOLAMOS_MAX_ENV);
    char buf[32], *e;
    size_t len = 0, n = strlen(dir) + 8;
    char *path = malloc(n);
    FILE *f = NULL;
    unsigned long v;

    if (env && *env) {
        free(path);
        v = strtoul(env, &e, 10);
        return *e || v > AMIGA_EMULATION_SLOTS_LIMIT ? VOLAMOS_SLOTS_DEFAULT : (unsigned)v;
    }
    if (path) {
        snprintf(path, n, "%s/max", dir);
        f = fopen(path, "r");
        free(path);
    }
    if (f) {
        len = fread(buf, 1, sizeof buf - 1, f);
        /* more than a number fits: not a number of slots */
        if (fgetc(f) != EOF)
            len = 0;
        fclose(f);
    }
    buf[len] = 0;
    e = buf;
    while (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')
        e++;
    if (*e < '0' || *e > '9')
        return VOLAMOS_SLOTS_DEFAULT;
    v = strtoul(e, &e, 10);
    while (*e == ' ' || *e == '\t' || *e == '\n' || *e == '\r')
        e++;
    return *e || !v || v > AMIGA_EMULATION_SLOTS_LIMIT ? VOLAMOS_SLOTS_DEFAULT : (unsigned)v;
}

int volamos_slot_take(const char *dir, int wait, double *waited)
{
    struct timespec t0;
    int fd;

    clock_gettime(CLOCK_MONOTONIC, &t0);
    fd = amiga_emulation_slot(dir, volamos_slot_max(dir), wait);
    *waited = since(&t0);
    return fd;
}
