/*
 * fake_volamos.c - a stand-in for volamos (tools/lib/volamos) in the tests
 * of the host compiles: built as `volamos` in a directory of its own, which
 * a test puts first in PATH.  What it does is set by environment variables:
 *
 *   FAKE_VOLAMOS_VERSION  the line `--version` prints (default
 *                         "volamos 0.25.0"; "" prints nothing)
 *   FAKE_VOLAMOS_ARGS     a file its arguments are written to, one per line
 *   FAKE_VOLAMOS_MATCH    the variables below act only when an argument
 *                         contains this text (else: exit 0, no output, or
 *                         FAKE_VOLAMOS_REAL)
 *   FAKE_VOLAMOS_REAL     the real volamos: a call the match does not hit
 *                         runs it with the same arguments
 *   FAKE_VOLAMOS_STDOUT   text written to standard output
 *   FAKE_VOLAMOS_STDERR   text written to standard error
 *   FAKE_VOLAMOS_TOUCH    VOLUME:PATH: the file PATH of the volume given
 *                         with -V VOLUME:DIR is created (DIR/PATH)
 *   FAKE_VOLAMOS_SLEEP    seconds it waits before it ends (a compile
 *                         that takes long)
 *   FAKE_VOLAMOS_SIGNAL   a signal number it kills itself with
 *   FAKE_VOLAMOS_EXIT     its exit status (default 0)
 */
#define _POSIX_C_SOURCE 200809L
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* the host path of VOLUME:PATH through the -V arguments (malloc'd), NULL: none */
static char *host_path(int argc, char **argv, const char *amiga)
{
    const char *colon = strchr(amiga, ':');

    if (!colon)
        return NULL;
    for (int i = 1; i + 1 < argc; i++) {
        const char *v = argv[i + 1], *c = strchr(v, ':');

        if (strcmp(argv[i], "-V") || !c || (size_t)(c - v) != (size_t)(colon - amiga)
            || strncmp(v, amiga, (size_t)(c - v)))
            continue;
        {
            char *p = malloc(strlen(c + 1) + strlen(colon + 1) + 2);

            if (p)
                sprintf(p, "%s/%s", c + 1, colon + 1);
            return p;
        }
    }
    return NULL;
}

int main(int argc, char **argv)
{
    const char *v = getenv("FAKE_VOLAMOS_VERSION"), *args = getenv("FAKE_VOLAMOS_ARGS");
    const char *match = getenv("FAKE_VOLAMOS_MATCH"), *e;
    int act = !match;

    if (argc == 2 && !strcmp(argv[1], "--version")) {
        if (!v)
            v = "volamos 0.25.0";
        if (*v)
            printf("%s\n", v);
        return 0;
    }
    if (args) {
        FILE *f = fopen(args, "w");

        for (int i = 1; f && i < argc; i++)
            fprintf(f, "%s\n", argv[i]);
        if (f)
            fclose(f);
    }
    for (int i = 1; !act && i < argc; i++)
        act = strstr(argv[i], match) != NULL;
    if (!act && (e = getenv("FAKE_VOLAMOS_REAL"))) {
        argv[0] = (char *)e;
        execv(e, argv);
        fprintf(stderr, "fake volamos: cannot run %s\n", e);
        return 98;
    }
    if (!act)
        return 0;
    if ((e = getenv("FAKE_VOLAMOS_STDOUT")))
        fputs(e, stdout);
    if ((e = getenv("FAKE_VOLAMOS_STDERR")))
        fputs(e, stderr);
    fflush(stdout);
    fflush(stderr);
    if ((e = getenv("FAKE_VOLAMOS_TOUCH"))) {
        char *p = host_path(argc, argv, e);
        FILE *f = p ? fopen(p, "w") : NULL;

        if (f)
            fclose(f);
        else
            fprintf(stderr, "fake volamos: cannot create %s\n", e);
        free(p);
    }
    if ((e = getenv("FAKE_VOLAMOS_SLEEP")))
        sleep((unsigned)atoi(e));
    if ((e = getenv("FAKE_VOLAMOS_SIGNAL")))
        raise(atoi(e));
    e = getenv("FAKE_VOLAMOS_EXIT");
    return e ? atoi(e) : 0;
}
