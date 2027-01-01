/*
 * test_amiga_emulation - configuration and script of amiga_emulation
 * (no emulator), the slots that limit the runs, the snapshot mode's
 * configuration, key, pruning, the marks of failed restores and of the
 * configurations used, and the purge of one owner's snapshots.
 */
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <fcntl.h>
#include <ftw.h>
#include <snitch/snitch.hpp>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
extern "C" {
#include "amiga_emulation.h"
}

/* writes text to dir/max ("" = removes it) */
static void put_max(const char *dir, const char *text)
{
    char path[96];
    FILE *f;

    snprintf(path, sizeof path, "%s/max", dir);
    remove(path);
    if (!*text)
        return;
    f = fopen(path, "wb");
    CHECK(f != nullptr);
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

/* the limit of the slot directory without AMIGA_EMULATION_MAX */
static unsigned max_of(const char *dir, const char *text)
{
    put_max(dir, text);
    return amiga_emulation_slot_max(dir);
}

/* number of lines of cfg that equal line */
static int lines_equal(const char *cfg, const char *line)
{
    size_t n = strlen(line);
    int count = 0;
    const char *p = cfg;

    while (*p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);

        if (len == n && !strncmp(p, line, n))
            count++;
        p += len + (e != nullptr);
    }
    return count;
}

static int key_lines(const char *cfg, const char *key)
{
    size_t n = strlen(key);
    int count = 0;
    const char *p = cfg;

    while (*p) {
        const char *e = strchr(p, '\n');
        size_t len = e ? (size_t)(e - p) : strlen(p);

        if (len > n && !strncmp(p, key, n) && p[n] == '=')
            count++;
        p += len + (e != nullptr);
    }
    return count;
}

/* a file of n bytes */
static void put_file(const char *path, size_t n)
{
    FILE *f;

    REQUIRE(path != nullptr);
    f = fopen(path, "wb");
    CHECK(f != nullptr);
    if (!f)
        return;
    while (n--)
        fputc('x', f);
    fclose(f);
}

/* the snapshot mode's configuration: the slot's fixed paths for TEST:
   and every mount, SNAP: after them; a mount named SNAP is refused */
static void snapshot_config(void)
{
    struct amiga_emulation_mount mounts[] = { { "CD", "/data/cd", 0 }, { "W", "/data/w", 1 } };
    struct amiga_emulation_mount snap[] = { { "snap", "/data/s", 1 } };
    struct amiga_emulation_params p = {};
    char err[200], *cfg, *again;

    p.mounts = mounts;
    p.nmounts = 2;
    cfg = amiga_emulation_snapshot_config(&p, "/emu", "/slots/slot-3", err, sizeof err);
    CHECK(cfg != nullptr);
    CHECK(cfg && lines_equal(cfg, "filesystem2=rw,DH1:TEST:/slots/slot-3/test,0") == 1);
    CHECK(cfg && lines_equal(cfg, "filesystem2=ro,DH2:CD:/slots/slot-3/mnt-0,0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf3=dir,rw,DH3:W:/slots/slot-3/mnt-1,0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf4=dir,rw,DH4:SNAP:/slots/slot-3/ctl,0") == 1);
    CHECK(cfg && !strstr(cfg, "/data/"));
    /* the mounts' host directories do not matter, only the slot */
    mounts[0].host_dir = "/elsewhere/cd";
    again = amiga_emulation_snapshot_config(&p, "/emu", "/slots/slot-3", err, sizeof err);
    CHECK(cfg && again && !strcmp(cfg, again));
    free(again);
    again = amiga_emulation_snapshot_config(&p, "/emu", "/slots/slot-4", err, sizeof err);
    CHECK(cfg && again && strcmp(cfg, again));
    free(again);
    free(cfg);

    /* broken: SNAP: is the mode's own volume; a slot path with a comma */
    p.mounts = snap;
    p.nmounts = 1;
    err[0] = 0;
    cfg = amiga_emulation_snapshot_config(&p, "/emu", "/slots/slot-3", err, sizeof err);
    CHECK(cfg == nullptr && strstr(err, "SNAP"));
    free(cfg);
    p.nmounts = 0;
    cfg = amiga_emulation_snapshot_config(&p, "/emu", "/slots,x/slot-3", err, sizeof err);
    CHECK(cfg == nullptr);
    free(cfg);

    /* the ROM and the hardfile by their real paths: two emulation
       directories with links to the same files give the same text */
    {
        static const char *const files[] = { "amiga-os-310-a1200.rom", "workbench-311.hdf" };
        char dir[] = "/tmp/amiga-emulation-snapreal-XXXXXX", path[160], link[160], real[160];
        char *a, *b;
        size_t i;
        int k;

        CHECK(mkdtemp(dir) != nullptr);
        for (k = 0; k < 3; k++) {
            snprintf(path, sizeof path, "%s/%c", dir, "rab"[k]);
            CHECK(mkdir(path, 0700) == 0);
        }
        for (i = 0; i < 2; i++) {
            snprintf(real, sizeof real, "%s/r/%s", dir, files[i]);
            put_file(real, 4);
            for (k = 1; k < 3; k++) {
                snprintf(link, sizeof link, "%s/%c/%s", dir, "rab"[k], files[i]);
                CHECK(symlink(real, link) == 0);
            }
        }
        snprintf(path, sizeof path, "%s/a", dir);
        a = amiga_emulation_snapshot_config(&p, path, "/slots/slot-3", err, sizeof err);
        snprintf(path, sizeof path, "%s/b", dir);
        b = amiga_emulation_snapshot_config(&p, path, "/slots/slot-3", err, sizeof err);
        CHECK(a && b && !strcmp(a, b));
        snprintf(real, sizeof real, "kickstart_rom_file=%s/r/%s", dir, files[0]);
        CHECK(a && lines_equal(a, real) == 1);
        snprintf(real, sizeof real, "hardfile2=ro,DH0:%s/r/%s,32,1,2,512,0,,uae0", dir, files[1]);
        CHECK(a && lines_equal(a, real) == 1);
        snprintf(real, sizeof real, "%s/a/", dir);
        CHECK(a && !strstr(a, real));
        free(a);
        free(b);
        /* broken: missing files stay as they are */
        a = amiga_emulation_snapshot_config(&p, "/emu", "/slots/slot-3", err, sizeof err);
        CHECK(a && lines_equal(a, "kickstart_rom_file=/emu/amiga-os-310-a1200.rom") == 1);
        free(a);
        for (i = 0; i < 2; i++)
            for (k = 0; k < 3; k++) {
                snprintf(path, sizeof path, "%s/%c/%s", dir, "rab"[k], files[i]);
                remove(path);
            }
        for (k = 0; k < 3; k++) {
            snprintf(path, sizeof path, "%s/%c", dir, "rab"[k]);
            rmdir(path);
        }
        CHECK(rmdir(dir) == 0);
    }
}

/* the key of params p with the emulation directory emu in slot slot_dir */
static unsigned long long key_of(const struct amiga_emulation_params *p, const char *emu,
                                 const char *slot_dir, const char *prog)
{
    char err[200], *cfg = amiga_emulation_snapshot_config(p, emu, slot_dir, err, sizeof err);
    unsigned long long k;

    CHECK(cfg != nullptr);
    if (!cfg)
        return 0;
    k = amiga_emulation_snapshot_key(cfg, slot_dir, p->machine, prog);
    free(cfg);
    return k;
}

/* the key: the same for the same inputs, whatever the slot and the
   session's directories; another one when an input of the booted state
   changes (the configuration: CPU, memory, a medium; each medium's
   identity: the ROM, the hardfile, rom.key; the machine; Amiberry); a
   missing file is a key of its own */
static void snapshot_key(void)
{
    static const char *const files[] = { "amiga-os-310-a1200.rom", "workbench-311.hdf",
                                         "rom.key", "amiberry", "cd.iso" };
    char dir[] = "/tmp/amiga-emulation-snapkey-XXXXXX", path[5][96], tmp[110], err[200], *cfg;
    struct amiga_emulation_mount mounts[] = { { "CD", "/data/cd", 0 }, { "W", "/data/w", 1 } };
    struct amiga_emulation_option ch[2];
    struct amiga_emulation_params p = {};
    struct timespec old[2] = { { 1000000000, 0 }, { 1000000000, 0 } };
    unsigned long long k0, k;
    const char *prog = path[3];
    size_t i;

    CHECK(mkdtemp(dir) != nullptr);
    for (i = 0; i < 5; i++) {
        snprintf(path[i], sizeof path[i], "%s/%s", dir, files[i]);
        if (i < 4)
            put_file(path[i], 16);
    }
    p.mounts = mounts;
    p.nmounts = 2;
    p.changes = ch;
    k0 = key_of(&p, dir, "/slots/slot-3", prog);
    /* stable: the same inputs again, another slot, other mount
       directories, another TEST: (the slot's), the explicit default
       machine is the default */
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);
    CHECK(key_of(&p, dir, "/slots/slot-4", prog) == k0);
    CHECK(key_of(&p, dir, "/elsewhere/run/amiga-emulation-slots/slot-0", prog) == k0);
    mounts[0].host_dir = "/other/cd";
    mounts[1].host_dir = "/other/w";
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);
    p.machine = "a1200";
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);
    /* broken: the slot's paths are normalised, not every path - a mount's
       volume, its access, the number of mounts change the key */
    mounts[1].writable = 0;
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0);
    mounts[1].writable = 1;
    mounts[0].volume = "CD2";
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0);
    mounts[0].volume = "CD";
    p.nmounts = 1;
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0);
    p.nmounts = 2;
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);

    /* the configuration: CPU, memory, a CD image (missing, then there) */
    ch[0] = (struct amiga_emulation_option){ "cpu_type", "68030" };
    p.nchanges = 1;
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    ch[0] = (struct amiga_emulation_option){ "chipmem_size", "4" };
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0 && key_of(&p, dir, "/slots/slot-3", prog) != k);
    ch[0] = (struct amiga_emulation_option){ "z3mem_size", "64" };
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0);
    ch[0] = (struct amiga_emulation_option){ "cdimage0", "@EMULATION_DIR@/cd.iso,image" };
    k = key_of(&p, dir, "/slots/slot-3", prog);
    CHECK(k != k0);
    put_file(path[4], 16);
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k);
    p.nchanges = 0;
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);

    /* the machine: the same configuration text under another name */
    cfg = amiga_emulation_snapshot_config(&p, dir, "/slots/slot-3", err, sizeof err);
    CHECK(cfg && amiga_emulation_snapshot_key(cfg, "/slots/slot-3", "a1200", prog) == k0);
    CHECK(cfg && amiga_emulation_snapshot_key(cfg, "/slots/slot-3", nullptr, prog) == k0);
    CHECK(cfg && amiga_emulation_snapshot_key(cfg, "/slots/slot-3", "a500", prog) != k0);
    free(cfg);
    p.machine = "a500";
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k0);
    p.machine = nullptr;

    /* each file's identity: the ROM's size, the hardfile's time, its
       size, rom.key, the program; another file at the same path */
    put_file(path[0], 17);
    CHECK(utimensat(AT_FDCWD, path[0], old, 0) == 0);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    CHECK(utimensat(AT_FDCWD, path[1], old, 0) == 0);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    CHECK(key_of(&p, dir, "/slots/slot-4", prog) == k0);
    put_file(path[1], 17);
    CHECK(utimensat(AT_FDCWD, path[1], old, 0) == 0);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    CHECK(utimensat(AT_FDCWD, path[2], old, 0) == 0);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    put_file(path[3], 17);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    /* the same size and time, another inode (made before the old one goes) */
    snprintf(tmp, sizeof tmp, "%s.new", path[0]);
    put_file(tmp, 17);
    CHECK(utimensat(AT_FDCWD, tmp, old, 0) == 0);
    CHECK(rename(tmp, path[0]) == 0);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    k0 = k;
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) == k0);
    /* without a session: the same key, from the emulation directory of p
       (or $AMIGA_EMULATION_DIR), and a key of 0 for a configuration that
       cannot be made */
    {
        struct amiga_emulation_params q = p;
        struct amiga_emulation_mount snap[] = { { "SNAP", "/data/s", 0 } };

        q.emulation_dir = dir;
        q.amiberry = prog;
        CHECK(amiga_emulation_inputs_key(&q) == k0);
        q.emulation_dir = nullptr;
        const char *had = getenv("AMIGA_EMULATION_DIR");
        std::string saved = had ? had : "";

        setenv("AMIGA_EMULATION_DIR", dir, 1);
        CHECK(amiga_emulation_inputs_key(&q) == k0);
        if (had)
            setenv("AMIGA_EMULATION_DIR", saved.c_str(), 1);
        else
            unsetenv("AMIGA_EMULATION_DIR");
        q.mounts = snap;
        q.nmounts = 1;
        q.emulation_dir = dir;
        CHECK(amiga_emulation_inputs_key(&q) == 0);
    }

    /* broken: files missing, a configuration without media */
    remove(path[2]);
    CHECK((k = key_of(&p, dir, "/slots/slot-3", prog)) != k0);
    remove(path[3]);
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k);
    remove(path[0]);
    remove(path[1]);
    CHECK(key_of(&p, dir, "/slots/slot-3", prog) != k);
    CHECK(amiga_emulation_snapshot_key("cpu_type=68020\n", nullptr, nullptr, prog)
          != amiga_emulation_snapshot_key("cpu_type=68030\n", nullptr, nullptr, prog));
    remove(path[4]);
    rmdir(dir);
}

/* $AMIGA_EMULATION_CHANGES: on top of the test's changes, replacing
   them for the same key, a key without "=" removed; a snapshot of its
   own; a bad entry fails */
static void env_changes(void)
{
    struct amiga_emulation_option ch[] = { { "sound_output", "normal" }, { "cpu_type", "68030" } };
    struct amiga_emulation_params p = {};
    unsigned long long id0;
    char err[200], *cfg;

    p.changes = ch;
    p.nchanges = 2;
    id0 = amiga_emulation_snapshot_config_id(&p);
    setenv("AMIGA_EMULATION_CHANGES", "cachesize=0;sound_output=none;chipmem_size;", 1);
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && key_lines(cfg, "cachesize") == 1 && lines_equal(cfg, "cachesize=0") == 1);
    CHECK(cfg && key_lines(cfg, "sound_output") == 1 && lines_equal(cfg, "sound_output=none") == 1);
    CHECK(cfg && key_lines(cfg, "chipmem_size") == 0);
    CHECK(cfg && lines_equal(cfg, "cpu_type=68030") == 1);
    free(cfg);
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    /* broken: an empty key */
    setenv("AMIGA_EMULATION_CHANGES", "cachesize=0;=1", 1);
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(!cfg && strstr(err, "AMIGA_EMULATION_CHANGES"));
    free(cfg);
    unsetenv("AMIGA_EMULATION_CHANGES");
    CHECK(amiga_emulation_snapshot_config_id(&p) == id0);
}

/* the configuration id: what the session asks for (machine, changes, the
   mounts' volumes and access), not the mounts' directories */
static void snapshot_config_id(void)
{
    struct amiga_emulation_mount mounts[] = { { "CD", "/data/cd", 0 }, { "W", "/data/w", 1 } };
    struct amiga_emulation_option ch[] = { { "cpu_type", "68030" }, { "chipmem_size", nullptr } };
    struct amiga_emulation_params p = {};
    unsigned long long id0;

    p.mounts = mounts;
    p.nmounts = 2;
    id0 = amiga_emulation_snapshot_config_id(&p);
    CHECK(amiga_emulation_snapshot_config_id(&p) == id0);
    mounts[0].host_dir = "/other/cd";
    CHECK(amiga_emulation_snapshot_config_id(&p) == id0);
    p.machine = "a1200";
    CHECK(amiga_emulation_snapshot_config_id(&p) == id0);
    /* broken: everything else is another configuration */
    p.machine = "a500";
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    p.machine = nullptr;
    mounts[1].writable = 0;
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    mounts[1].writable = 1;
    mounts[1].volume = "X";
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    mounts[1].volume = "W";
    p.nmounts = 1;
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    p.nmounts = 2;
    p.changes = ch;
    p.nchanges = 1;
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    ch[0].value = "68040";
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    p.nchanges = 2;
    CHECK(amiga_emulation_snapshot_config_id(&p) != id0);
    p.nchanges = 0;
    CHECK(amiga_emulation_snapshot_config_id(&p) == id0);
}

/* a save drops the owner's snapshots of the same configuration id with
   another key and the owner's older names; nothing else */
static void snapshot_drop_stale(void)
{
    char dir[] = "/tmp/amiga-emulation-snapstale-XXXXXX", path[256], *n;
    const char *own = "/build/one", *other = "/build/two";
    struct {
        const char *owner;
        unsigned long long id, key;
        int gone;
    } snaps[] = {
        { "/build/one", 1, 0x10, 0 },   /* the current one */
        { "/build/one", 1, 0x11, 1 },   /* stale: another key */
        { "/build/one", 1, 0x12, 1 },
        { "/build/one", 2, 0x11, 0 },   /* another configuration */
        { "/build/two", 1, 0x11, 0 },   /* another owner */
        { nullptr, 1, 0x11, 0 },           /* no owner */
    };
    size_t i;

    CHECK(mkdtemp(dir) != nullptr);
    for (i = 0; i < sizeof snaps / sizeof snaps[0]; i++) {
        n = amiga_emulation_snapshot_name(snaps[i].owner, snaps[i].id, snaps[i].key);
        CHECK(n && strlen(n) == strlen("snap---.uss") + 48);
        snprintf(path, sizeof path, "%s/%s", dir, n ? n : "x");
        put_file(path, 4);
        free(n);
    }
    /* the owner's old name (no id), another owner's, a save in progress */
    snprintf(path, sizeof path, "%s/snap-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(own), 0x11ULL);
    put_file(path, 4);
    snprintf(path, sizeof path, "%s/snap-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(other), 0x11ULL);
    put_file(path, 4);
    snprintf(path, sizeof path, "%s/save-%016llx-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(own), 1ULL, 0x13ULL);
    put_file(path, 4);
    CHECK(amiga_emulation_snapshot_drop_stale(dir, own, 1, 0x10) == 3);
    for (i = 0; i < sizeof snaps / sizeof snaps[0]; i++) {
        n = amiga_emulation_snapshot_name(snaps[i].owner, snaps[i].id, snaps[i].key);
        snprintf(path, sizeof path, "%s/%s", dir, n ? n : "x");
        CHECK(!access(path, F_OK) == !snaps[i].gone);
        remove(path);
        free(n);
    }
    snprintf(path, sizeof path, "%s/snap-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(own), 0x11ULL);
    CHECK(access(path, F_OK) && errno == ENOENT);
    snprintf(path, sizeof path, "%s/snap-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(other), 0x11ULL);
    CHECK(!access(path, F_OK));
    remove(path);
    snprintf(path, sizeof path, "%s/save-%016llx-%016llx-%016llx.uss", dir,
             amiga_emulation_snapshot_owner(own), 1ULL, 0x13ULL);
    CHECK(!access(path, F_OK));
    remove(path);
    CHECK(amiga_emulation_snapshot_drop_stale(dir, own, 1, 0x10) == 0);
    CHECK(rmdir(dir) == 0);
    /* broken: no directory */
    CHECK(amiga_emulation_snapshot_drop_stale(dir, own, 1, 0x10) == -1);
}

/* pruning: the newest keep snap-*.uss stay, left-over save-*.uss and the
   older ones go, other files stay */
static void snapshot_prune(void)
{
    static const char *const names[] = { "snap-0000000000000001.uss", "snap-0000000000000002.uss",
                                         "snap-0000000000000003.uss", "snap-0000000000000004.uss" };
    char dir[] = "/tmp/amiga-emulation-snapprune-XXXXXX", path[128];
    size_t i;

    CHECK(mkdtemp(dir) != nullptr);
    for (i = 0; i < 4; i++) {
        /* names[i] used at time 1000 + i, names[3] last */
        struct timespec t[2] = { { 1000 + (time_t)i, 0 }, { 1000 + (time_t)i, 0 } };

        snprintf(path, sizeof path, "%s/%s", dir, names[i]);
        put_file(path, 4);
        CHECK(utimensat(AT_FDCWD, path, t, 0) == 0);
    }
    snprintf(path, sizeof path, "%s/save-0000000000000005.uss", dir);
    put_file(path, 4);
    snprintf(path, sizeof path, "%s/other.uss", dir);
    put_file(path, 4);
    snprintf(path, sizeof path, "%s/snap-.uss", dir);
    put_file(path, 4);
    /* the marks of a failed restore (.nostart): of a snapshot that is
       pruned now, of one that stays, of one that is gone already */
    for (i = 0; i < 4; i += 2) {
        snprintf(path, sizeof path, "%s/%s.nostart", dir, names[i]);
        put_file(path, 0);
    }
    snprintf(path, sizeof path, "%s/snap-0000000000000009.uss.nostart", dir);
    put_file(path, 0);
    /* save-*.uss, then the two oldest (the marks are not counted) */
    CHECK(amiga_emulation_snapshot_prune(dir, 2) == 3);
    for (i = 0; i < 4; i++) {
        snprintf(path, sizeof path, "%s/%s", dir, names[i]);
        CHECK(!access(path, F_OK) == (i >= 2));
    }
    snprintf(path, sizeof path, "%s/%s.nostart", dir, names[0]);
    CHECK(access(path, F_OK) && errno == ENOENT);
    snprintf(path, sizeof path, "%s/snap-0000000000000009.uss.nostart", dir);
    CHECK(access(path, F_OK) && errno == ENOENT);
    snprintf(path, sizeof path, "%s/%s.nostart", dir, names[2]);
    CHECK(!access(path, F_OK));
    /* names[2] pruned: its mark with it */
    CHECK(amiga_emulation_snapshot_prune(dir, 1) == 1);
    CHECK(access(path, F_OK) && errno == ENOENT);
    snprintf(path, sizeof path, "%s/other.uss", dir);
    CHECK(!access(path, F_OK));
    CHECK(amiga_emulation_snapshot_prune(dir, 1) == 0);
    CHECK(amiga_emulation_snapshot_prune(dir, 0) == 1);
    remove(path);
    snprintf(path, sizeof path, "%s/snap-.uss", dir);
    remove(path);
    CHECK(rmdir(dir) == 0);
    /* broken: no directory */
    CHECK(amiga_emulation_snapshot_prune(dir, 2) == -1);
}

static int rm_entry(const char *path, const struct stat *st, int flag, struct FTW *ftw)
{
    (void)st; (void)flag; (void)ftw;
    remove(path);
    return 0;
}

/* a kept snapshot whose restore gets no start: kept with a mark the first
   time, removed with the mark the second; a start in between removes the
   mark.  A configuration is shared if a session of it started within the
   window: the first use is not, the second is, one after the window is
   not; the mark is per owner and id. */
static void snapshot_marks(void)
{
    char dir[] = "/tmp/amiga-emulation-marks-XXXXXX", snap[128], mark[160], use[160];
    struct timespec old[2] = { { 0, UTIME_NOW }, { 0, UTIME_NOW } };
    struct timespec t;

    CHECK(mkdtemp(dir) != nullptr);
    snprintf(snap, sizeof snap, "%s/snap-1-2-3.uss", dir);
    snprintf(mark, sizeof mark, "%s.nostart", snap);
    put_file(snap, 4);
    CHECK(amiga_emulation_snapshot_no_start(snap, 0) == 0);
    CHECK(!access(snap, F_OK) && !access(mark, F_OK));
    /* a restore that starts: the mark goes, the next failure keeps it again */
    CHECK(amiga_emulation_snapshot_no_start(snap, 1) == 0);
    CHECK(!access(snap, F_OK) && access(mark, F_OK) && errno == ENOENT);
    CHECK(amiga_emulation_snapshot_no_start(snap, 0) == 0);
    CHECK(!access(snap, F_OK) && !access(mark, F_OK));
    /* the second in a row: both removed */
    CHECK(amiga_emulation_snapshot_no_start(snap, 0) == 1);
    CHECK(access(snap, F_OK) && errno == ENOENT && access(mark, F_OK) && errno == ENOENT);
    /* broken: the mark cannot be made (no directory) */
    snprintf(mark, sizeof mark, "%s/none/snap-1-2-3.uss", dir);
    CHECK(amiga_emulation_snapshot_no_start(mark, 0) == -1);

    CHECK(amiga_emulation_snapshot_shared(dir, "/build/one", 5, 600) == 0);
    CHECK(amiga_emulation_snapshot_shared(dir, "/build/one", 5, 600) == 1);
    CHECK(amiga_emulation_snapshot_shared(dir, "/build/one", 6, 600) == 0);
    CHECK(amiga_emulation_snapshot_shared(dir, "/build/two", 5, 600) == 0);
    CHECK(amiga_emulation_snapshot_shared(dir, nullptr, 5, 600) == 0);
    /* the last use 601 s ago: outside the window; the call touches it */
    snprintf(use, sizeof use, "%s/use-%016llx-%016llx", dir, amiga_emulation_snapshot_owner("/build/one"),
             5ULL);
    clock_gettime(CLOCK_REALTIME, &t);
    old[0].tv_sec = old[1].tv_sec = t.tv_sec - 601;
    old[0].tv_nsec = old[1].tv_nsec = 0;
    CHECK(utimensat(AT_FDCWD, use, old, 0) == 0);
    CHECK(amiga_emulation_snapshot_shared(dir, "/build/one", 5, 600) == 0);
    CHECK(amiga_emulation_snapshot_shared(dir, "/build/one", 5, 600) == 1);
    /* broken: no directory */
    snprintf(mark, sizeof mark, "%s/none", dir);
    CHECK(amiga_emulation_snapshot_shared(mark, "/build/one", 5, 600) == -1);
    nftw(dir, rm_entry, 8, FTW_DEPTH | FTW_PHYS);
}

/* a/b/c, malloc'd (the test case fails without memory) */
static char *str_cat3(const char *a, const char *b, const char *c)
{
    size_t n = strlen(a) + strlen(b) + strlen(c) + 1;
    char *s = static_cast<char *>(malloc(n));

    REQUIRE(s != nullptr);
    snprintf(s, n, "%s%s%s", a, b, c);
    return s;
}

/* the owner in the file name; the purge removes one owner's snapshots in
   every slot of a temporary XDG_RUNTIME_DIR and nothing else */
static void snapshot_purge(void)
{
    char rt[] = "/tmp/amiga-emulation-purge-XXXXXX", path[256], *a, *b, *n;
    char *oxdg = getenv("XDG_RUNTIME_DIR") ? strdup(getenv("XDG_RUNTIME_DIR")) : nullptr;
    const char *own = "/build/one", *other = "/build/two";
    char *keep[16], *gone[16];
    size_t nk = 0, ng = 0, i;
    int s;

    /* the owner hash: 0 only without owner, stable, a link is the same */
    CHECK(amiga_emulation_snapshot_owner(nullptr) == 0 && amiga_emulation_snapshot_owner("") == 0);
    CHECK(amiga_emulation_snapshot_owner(own) != 0);
    CHECK(amiga_emulation_snapshot_owner(own) == amiga_emulation_snapshot_owner(own));
    CHECK(amiga_emulation_snapshot_owner(own) != amiga_emulation_snapshot_owner(other));
    n = amiga_emulation_snapshot_name(nullptr, 0x56, 0x1234);
    CHECK(n && !strcmp(n, "snap-0000000000000000-0000000000000056-0000000000001234.uss"));
    free(n);
    a = amiga_emulation_snapshot_name(own, 1, 1);
    b = amiga_emulation_snapshot_name(other, 1, 1);
    CHECK(a && b && strcmp(a, b) && strlen(a) == strlen("snap---.uss") + 48);
    free(a);
    free(b);

    CHECK(mkdtemp(rt) != nullptr);
    setenv("XDG_RUNTIME_DIR", rt, 1);
    /* broken: no slot directory yet */
    CHECK(amiga_emulation_snapshot_purge(own) == -1);
    snprintf(path, sizeof path, "%s/amiga-emulation-slots", rt);
    CHECK(mkdir(path, 0700) == 0);
    CHECK(amiga_emulation_snapshot_purge(own) == 0);
    {
        /* a link to the real directory is the same owner */
        char real[] = "/tmp/amiga-emulation-owner-XXXXXX", link[64];

        CHECK(mkdtemp(real) != nullptr);
        snprintf(link, sizeof link, "%s-link", real);
        CHECK(symlink(real, link) == 0);
        CHECK(amiga_emulation_snapshot_owner(link) == amiga_emulation_snapshot_owner(real));
        remove(link);
        rmdir(real);
    }
    for (s = 0; s < 2; s++) {
        snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-%d", rt, s);
        CHECK(mkdir(path, 0700) == 0);
        for (i = 0; i < 2; i++) {
            char *mine = amiga_emulation_snapshot_name(own, 7, 0x10 + i);
            char *theirs = amiga_emulation_snapshot_name(other, 7, 0x10 + i);
            char *none = amiga_emulation_snapshot_name(nullptr, 7, 0x10 + i);

            gone[ng] = mine ? str_cat3(path, "/", mine) : nullptr;
            put_file(gone[ng++], 4);
            keep[nk] = theirs ? str_cat3(path, "/", theirs) : nullptr;
            put_file(keep[nk++], 4);
            if (!i) {
                keep[nk] = none ? str_cat3(path, "/", none) : nullptr;
                put_file(keep[nk++], 4);
            }
            free(mine);
            free(theirs);
            free(none);
        }
        /* the owner's left-over save, an old name without owner, others */
        snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-%d/save-%016llx-%016llx.uss",
                 rt, s, amiga_emulation_snapshot_owner(own), 0x99ULL);
        gone[ng] = strdup(path);
        put_file(gone[ng++], 4);
        snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-%d/snap-0000000000000007.uss", rt,
                 s);
        keep[nk] = strdup(path);
        put_file(keep[nk++], 4);
    }
    /* a slot-K.lock and a directory not called slot-K with the owner's name */
    snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-0.lock", rt);
    keep[nk] = strdup(path);
    put_file(keep[nk++], 0);
    snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-x", rt);
    CHECK(mkdir(path, 0700) == 0);
    n = amiga_emulation_snapshot_name(own, 7, 0x10);
    keep[nk] = n ? str_cat3(path, "/", n) : nullptr;
    put_file(keep[nk++], 4);
    free(n);

    CHECK(ng == 6 && nk == 10);
    CHECK(amiga_emulation_snapshot_purge(own) == 6);
    for (i = 0; i < ng; i++)
        CHECK(gone[i] && access(gone[i], F_OK) && errno == ENOENT);
    for (i = 0; i < nk; i++)
        CHECK(keep[i] && !access(keep[i], F_OK));
    CHECK(amiga_emulation_snapshot_purge(own) == 0);
    /* the other owner's: 2 per slot */
    CHECK(amiga_emulation_snapshot_purge(other) == 4);
    CHECK(amiga_emulation_snapshot_purge(nullptr) == 2);
    /* the marks: the owner's .nostart in a slot and use- in the slot
       directory go, the other owner's stay; they are not counted */
    snprintf(path, sizeof path, "%s/amiga-emulation-slots", rt);
    CHECK(amiga_emulation_snapshot_shared(path, own, 7, 600) == 0);
    CHECK(amiga_emulation_snapshot_shared(path, other, 7, 600) == 0);
    n = amiga_emulation_snapshot_name(own, 7, 0x10);
    a = n ? str_cat3(path, "/slot-1/", n) : nullptr;
    b = a ? str_cat3(a, ".nostart", "") : nullptr;
    put_file(b, 0);
    free(n);
    CHECK(amiga_emulation_snapshot_purge(own) == 0);
    CHECK(b && access(b, F_OK) && errno == ENOENT);
    free(a);
    free(b);
    a = str_cat3(path, "/use-", "");
    {
        char mine[300], theirs[300];

        snprintf(mine, sizeof mine, "%s%016llx-%016llx", a, amiga_emulation_snapshot_owner(own), 7ULL);
        snprintf(theirs, sizeof theirs, "%s%016llx-%016llx", a, amiga_emulation_snapshot_owner(other),
                 7ULL);
        CHECK(access(mine, F_OK) && errno == ENOENT);
        CHECK(!access(theirs, F_OK));
        CHECK(amiga_emulation_snapshot_purge(other) == 0);
        CHECK(access(theirs, F_OK) && errno == ENOENT);
    }
    free(a);
    for (i = 0; i < ng; i++)
        free(gone[i]);
    for (i = 0; i < nk; i++) {
        if (keep[i])
            remove(keep[i]);
        free(keep[i]);
    }
    for (s = 0; s < 2; s++) {
        snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-%d", rt, s);
        CHECK(rmdir(path) == 0);
    }
    snprintf(path, sizeof path, "%s/amiga-emulation-slots/slot-x", rt);
    CHECK(rmdir(path) == 0);
    snprintf(path, sizeof path, "%s/amiga-emulation-slots", rt);
    CHECK(rmdir(path) == 0);
    CHECK(rmdir(rt) == 0);
    if (oxdg)
        setenv("XDG_RUNTIME_DIR", oxdg, 1);
    else
        unsetenv("XDG_RUNTIME_DIR");
    free(oxdg);
}

/* the halt check: answers of GET_CPU_REGS in a row */
static void cpu_halted(void)
{
#define REGS(pc, sr) "OK\tD0=00000001\tD1=00000000\tA7=40140318\tPC=" pc "\tSR=" sr \
                     "\tT=0\tS=0\tUSP=4014024C\tISP=40002338"
    /* the halts of the tests: a jump to no memory (user mode, mask 7),
       a double fault (supervisor mode, mask 7) */
    CHECK(amiga_emulation_cpu_halted(REGS("FFFFFFAC", "0700"), REGS("FFFFFFAC", "0700")));
    CHECK(amiga_emulation_cpu_halted(REGS("00F81234", "2708"), REGS("00F81234", "2708")));
    CHECK(amiga_emulation_cpu_halted(REGS("00F81234", "27ff"), REGS("00F81234", "27ff")));
    /* the SR as the last field */
    CHECK(amiga_emulation_cpu_halted("OK\tPC=00000000\tSR=2700", "OK\tPC=00000000\tSR=2700"));
    /* running: another mask, or the registers changed */
    CHECK(!amiga_emulation_cpu_halted(REGS("00F81234", "2000"), REGS("00F81234", "2000")));
    CHECK(!amiga_emulation_cpu_halted(REGS("00F81234", "2600"), REGS("00F81234", "2600")));
    CHECK(!amiga_emulation_cpu_halted(REGS("00F81234", "2700"), REGS("00F81236", "2700")));
    CHECK(!amiga_emulation_cpu_halted(REGS("00F81234", "2000"), REGS("00F81234", "2700")));
    /* broken on purpose: no answer, no OK, no SR or not four hex digits */
    CHECK(!amiga_emulation_cpu_halted(nullptr, REGS("FFFFFFAC", "0700")));
    CHECK(!amiga_emulation_cpu_halted(REGS("FFFFFFAC", "0700"), nullptr));
    CHECK(!amiga_emulation_cpu_halted("", ""));
    CHECK(!amiga_emulation_cpu_halted("OK", "OK"));
    CHECK(!amiga_emulation_cpu_halted("ERR\tSR=2700", "ERR\tSR=2700"));
    CHECK(!amiga_emulation_cpu_halted("OK\tPC=0\tXSR=2700", "OK\tPC=0\tXSR=2700"));
    CHECK(!amiga_emulation_cpu_halted("OK\tPC=0 SR=2700", "OK\tPC=0 SR=2700"));  /* no tab before */
    CHECK(!amiga_emulation_cpu_halted(REGS("0", "27G0"), REGS("0", "27G0")));
    CHECK(!amiga_emulation_cpu_halted(REGS("0", "270"), REGS("0", "270")));
    CHECK(!amiga_emulation_cpu_halted(REGS("0", "27000"), REGS("0", "27000")));
    CHECK(!amiga_emulation_cpu_halted("OK\tSR=", "OK\tSR="));
#undef REGS
    CHECK(!strcmp(amiga_emulation_status_name(AMIGA_EMULATION_HALT), "halt"));
    CHECK(!strcmp(amiga_emulation_status_name(AMIGA_EMULATION_TIMEOUT), "timeout"));
}


/* the hang check: the signature of a directory tree and the tracker that
   says how long it has not changed */
static void write_text(const char *dir, const char *name, const char *text)
{
    char path[512];
    FILE *f;

    snprintf(path, sizeof path, "%s/%s", dir, name);
    f = fopen(path, "wb");
    CHECK(f != nullptr);
    if (f) {
        fputs(text, f);
        fclose(f);
    }
}

static void hang_check(void)
{
    char dir[] = "/tmp/amiga-emulation-hang-XXXXXX", sub[600];
    unsigned long long s0 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0;
    struct amiga_emulation_quiet q = {};
    struct timespec t1 = { 0, 1000000 };    /* 1 ms: a touch changes the time */
    struct timespec ts[2] = { { 1000000000, 0 }, { 1000000000, 0 } };
    char path[700];

    CHECK(mkdtemp(dir) != nullptr);
    snprintf(sub, sizeof sub, "%s/out", dir);
    CHECK(mkdir(sub, 0700) == 0);
    write_text(sub, "session.log", "one\n");
    CHECK(amiga_emulation_tree_signature(dir, &s0) == 0);
    CHECK(amiga_emulation_tree_signature(dir, &s1) == 0 && s1 == s0);   /* stable */
    /* a file written to (its size), added, removed, touched: every one changes it */
    write_text(sub, "session.log", "one\ntwo\n");
    CHECK(amiga_emulation_tree_signature(dir, &s2) == 0 && s2 != s0);
    write_text(sub, "x.run", "");
    CHECK(amiga_emulation_tree_signature(dir, &s3) == 0 && s3 != s2);
    snprintf(path, sizeof path, "%s/x.run", sub);
    CHECK(remove(path) == 0);
    CHECK(amiga_emulation_tree_signature(dir, &s4) == 0 && s4 != s3);
    snprintf(path, sizeof path, "%s/session.log", sub);
    nanosleep(&t1, nullptr);
    CHECK(utimensat(AT_FDCWD, path, ts, 0) == 0);                       /* same size, other time */
    CHECK(amiga_emulation_tree_signature(dir, &s5) == 0 && s5 != s4);
    /* broken on purpose: a directory that is not there, a file instead of a tree */
    CHECK(amiga_emulation_tree_signature("/tmp/amiga-emulation-hang-none", &s0) < 0);
    snprintf(path, sizeof path, "%s/out/none", dir);
    CHECK(amiga_emulation_tree_signature(path, &s0) < 0);
    snprintf(path, sizeof path, "%s/out/session.log", dir);
    remove(path);
    snprintf(path, sizeof path, "%s/out", dir);
    remove(path);
    remove(dir);

    /* the tracker: the first call is the baseline, a change starts again */
    CHECK(!amiga_emulation_quiet_check(&q, 7, 100.0, 20));
    CHECK(!amiga_emulation_quiet_check(&q, 7, 119.9, 20));
    CHECK(amiga_emulation_quiet_check(&q, 7, 120.0, 20));       /* quiet for 20 s */
    CHECK(amiga_emulation_quiet_check(&q, 7, 500.0, 20));       /* and stays so */
    CHECK(!amiga_emulation_quiet_check(&q, 8, 501.0, 20));      /* a change */
    CHECK(!amiga_emulation_quiet_check(&q, 8, 520.9, 20));      /* 19.9 s since the change */
    CHECK(amiga_emulation_quiet_check(&q, 8, 521.0, 20));
    /* broken on purpose: a checker that never changes its answer would end a
       job that keeps writing (no end while the signature moves) or never end a
       silent one; 0 seconds is off */
    memset(&q, 0, sizeof q);
    CHECK(!amiga_emulation_quiet_check(&q, 1, 0.0, 5));
    CHECK(!amiga_emulation_quiet_check(&q, 2, 4.0, 5));
    CHECK(!amiga_emulation_quiet_check(&q, 3, 8.0, 5));
    CHECK(!amiga_emulation_quiet_check(&q, 4, 12.0, 5));        /* writes every 4 s: never silent */
    CHECK(!amiga_emulation_quiet_check(&q, 4, 1000.0, 0));      /* off */
}

TEST_CASE("amiga_emulation: configuration, script, slots and snapshot helpers", "[amiga_emulation]")
{
    struct amiga_emulation_option ch[] = {
        { "sound_output", "normal" },           /* replaced */
        { "chipmem_size", nullptr },               /* removed */
        { "serial_port", "TCP://127.0.0.1:1234" },  /* new */
    };
    struct amiga_emulation_mount mounts[] = { { "CD", "/data/cd", 0 }, { "W", "/data/w", 1 } };
    struct amiga_emulation_params p = {};
    char err[200], *cfg, *s;
    const struct timespec settle = { 0, 600000000 };

    /* the configuration as the test asks for it, not as the caller's
       environment changes it */
    unsetenv("AMIGA_EMULATION_CHANGES");

    /* default: placeholders replaced, TEST: as DH1 */
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg != nullptr);
    CHECK(cfg && !strstr(cfg, "@EMULATION_DIR@"));
    CHECK(cfg && lines_equal(cfg, "kickstart_rom_file=/emu/amiga-os-310-a1200.rom") == 1);
    CHECK(cfg && lines_equal(cfg, "hardfile2=ro,DH0:/emu/workbench-311.hdf,32,1,2,512,0,,uae0") == 1);
    CHECK(cfg && lines_equal(cfg, "filesystem2=rw,DH1:TEST:/run/test,0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf1=dir,rw,DH1:TEST:/run/test,0") == 1);
    CHECK(cfg && lines_equal(cfg, "use_gui=no") == 1 && lines_equal(cfg, "sound_output=interrupts") == 1);
    CHECK(cfg && key_lines(cfg, "gfxcard_size") == 0);
    free(cfg);

    /* changes and mounts */
    p.changes = ch;
    p.nchanges = 3;
    p.mounts = mounts;
    p.nmounts = 2;
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && key_lines(cfg, "sound_output") == 1 && lines_equal(cfg, "sound_output=normal") == 1);
    CHECK(cfg && key_lines(cfg, "chipmem_size") == 0);
    CHECK(cfg && lines_equal(cfg, "serial_port=TCP://127.0.0.1:1234") == 1);
    CHECK(cfg && lines_equal(cfg, "filesystem2=ro,DH2:CD:/data/cd,0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf3=dir,rw,DH3:W:/data/w,0") == 1);
    free(cfg);

    /* the RTG variant */
    p.changes = amiga_emulation_rtg;
    p.nchanges = amiga_emulation_rtg_count;
    p.nmounts = 0;
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && lines_equal(cfg, "gfxcard_size=16") == 1 && lines_equal(cfg, "gfxcard_type=ZorroIII") == 1);
    CHECK(cfg && key_lines(cfg, "hardfile2") == 1
          && lines_equal(cfg, "hardfile2=ro,DH0:/emu/workbench-311-rtg.hdf,32,1,2,512,0,,uae0") == 1);
    free(cfg);

    /* the machines: a1200 is the default; a500 has its own template */
    p.nchanges = 0;
    p.machine = "a1200";
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && lines_equal(cfg, "kickstart_rom_file=/emu/amiga-os-310-a1200.rom") == 1);
    free(cfg);
    p.machine = "a500";
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && !strstr(cfg, "@EMULATION_DIR@"));
    CHECK(cfg && lines_equal(cfg, "kickstart_rom_file=/emu/amiga-os-130.rom") == 1);
    CHECK(cfg && lines_equal(cfg, "hardfile2=ro,DH0:/emu/workbench-135.hdf,0,0,0,512,0,,uae0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf0=hdf,ro,DH0:/emu/workbench-135.hdf,0,0,0,512,0,,uae0") == 1);
    CHECK(cfg && key_lines(cfg, "hardfile2") == 1 && key_lines(cfg, "uaehf0") == 1);
    CHECK(cfg && lines_equal(cfg, "cpu_model=68000") == 1 && lines_equal(cfg, "cpu_24bit_addressing=true") == 1);
    CHECK(cfg && lines_equal(cfg, "chipset=ecs_agnus") == 1 && lines_equal(cfg, "use_gui=no") == 1);
    CHECK(cfg && lines_equal(cfg, "filesystem2=rw,DH1:TEST:/run/test,0") == 1);
    CHECK(cfg && lines_equal(cfg, "uaehf1=dir,rw,DH1:TEST:/run/test,0") == 1);
    /* nothing of the user's host in it */
    CHECK(cfg && !strstr(cfg, "amiberry.") && !strstr(cfg, "/home/") && key_lines(cfg, "gfx_width") == 0);
    free(cfg);
    p.machine = "a500-68010";
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && key_lines(cfg, "cpu_model") == 1 && lines_equal(cfg, "cpu_model=68010") == 1);
    CHECK(cfg && key_lines(cfg, "cpu_type") == 1 && lines_equal(cfg, "cpu_type=68010") == 1);
    CHECK(cfg && lines_equal(cfg, "kickstart_rom_file=/emu/amiga-os-130.rom") == 1);
    free(cfg);
    /* a500-204: the A500+ with Kickstart 2.04; the machine's changes get
       the emulation directory as the template's lines do */
    p.machine = "a500-204";
    cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
    CHECK(cfg && key_lines(cfg, "kickstart_rom_file") == 1
          && lines_equal(cfg, "kickstart_rom_file=/emu/amiga-os-204.rom") == 1);
    CHECK(cfg && key_lines(cfg, "hardfile2") == 1
          && lines_equal(cfg, "hardfile2=ro,DH0:/emu/workbench-211.hdf,0,0,0,512,0,,uae0") == 1);
    CHECK(cfg && key_lines(cfg, "uaehf0") == 1
          && lines_equal(cfg, "uaehf0=hdf,ro,DH0:/emu/workbench-211.hdf,0,0,0,512,0,,uae0") == 1);
    CHECK(cfg && key_lines(cfg, "chipset") == 1 && lines_equal(cfg, "chipset=ecs") == 1);
    CHECK(cfg && key_lines(cfg, "chipset_compatible") == 1
          && lines_equal(cfg, "chipset_compatible=A500+") == 1);
    CHECK(cfg && lines_equal(cfg, "cpu_model=68000") == 1 && !strstr(cfg, "@EMULATION_DIR@"));
    free(cfg);
    p.machine = "a500-68010";
    /* a change of the test wins over the machine's */
    {
        struct amiga_emulation_option cpu[] = { { "cpu_model", "68020" } };

        p.changes = cpu;
        p.nchanges = 1;
        cfg = amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err);
        CHECK(cfg && key_lines(cfg, "cpu_model") == 1 && lines_equal(cfg, "cpu_model=68020") == 1);
        CHECK(cfg && lines_equal(cfg, "cpu_type=68010") == 1);
        free(cfg);
        p.nchanges = 0;
    }
    /* refused: an unknown machine */
    CHECK(amiga_emulation_machine_known(nullptr) && amiga_emulation_machine_known("a500-68010"));
    CHECK(!amiga_emulation_machine_known("a3000") && !amiga_emulation_machine_known(""));
    CHECK(amiga_emulation_machine_kickstart(nullptr) == 40
          && amiga_emulation_machine_kickstart("a1200") == 40);
    CHECK(amiga_emulation_machine_kickstart("a500") == 34
          && amiga_emulation_machine_kickstart("a500-68010") == 34);
    CHECK(amiga_emulation_machine_known("a500-204")
          && amiga_emulation_machine_kickstart("a500-204") == 37);
    CHECK(amiga_emulation_machine_kickstart("a3000") == 0);
    p.machine = "a3000";
    CHECK(amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err) == nullptr
          && strstr(err, "unknown machine"));
    p.machine = nullptr;

    /* refused: commas in paths, TEST as extra volume */
    p.nchanges = 0;
    CHECK(amiga_emulation_config(&p, "/emu", "/run,test", err, sizeof err) == nullptr);
    mounts[0].volume = "TEST";
    p.nmounts = 1;
    CHECK(amiga_emulation_config(&p, "/emu", "/run/test", err, sizeof err) == nullptr && strstr(err, "bad mount"));

    /* the script: the start mark (the crash check), FailAt, the text, the end mark */
    s = amiga_emulation_script("Echo hi");
    CHECK(s && strstr(s, "\nEcho >TEST:run.started \"\"\nFailAt 1000\nEcho hi\nEcho >TEST:run.done \"done\"\n"));
    free(s);
    s = amiga_emulation_script(nullptr);
    CHECK(s && strstr(s, "FailAt 1000\nEcho >TEST:run.done \"done\"\n"));
    free(s);

    /* the slots: max of them, the next waits (here: refused), a freed
       one is taken again; max 0 means no limit */
    {
        char dir[] = "/tmp/amiga-emulation-slottest-XXXXXX";
        int a, b, c;

        CHECK(mkdtemp(dir) != nullptr);
        a = amiga_emulation_slot(dir, 2, 0);
        b = amiga_emulation_slot(dir, 2, 0);
        c = amiga_emulation_slot(dir, 2, 0);
        CHECK(a >= 0 && b >= 0 && c < 0);
        close(a);
        c = amiga_emulation_slot(dir, 2, 0);
        CHECK(c >= 0);
        close(b);
        close(c);
        a = amiga_emulation_slot(dir, 0, 0);
        CHECK(a >= 0);
        close(a);
        CHECK(amiga_emulation_slot("/nonexistent/dir/slots", 2, 0) < 0);

        /* the limit: the environment, else the file max, else the default - also
           for broken files (garbage, 0, too large, negative, two
           numbers, a number with garbage behind it, too long) */
        {
            char *old = getenv("AMIGA_EMULATION_MAX");
            char *saved = old ? strdup(old) : nullptr;
            char big[200];
            /* the default without a limit file: 60 % of the processors
               online, rounded, at least 1, at most the limit of the file;
               the count is a parameter (the table), the machine's own for
               the defaults below */
            struct { long cpus; unsigned slots; } table[] = {
                { 16, 10 }, { 8, 5 }, { 4, 2 }, { 3, 2 }, { 2, 1 }, { 1, 1 },
                { 10, 6 }, { 12, 7 }, { 64, 38 }, { 107, 64 }, { 1000, 64 },
                { 0, 1 }, { -4, 1 }, { 1L << 40, 64 }
            };
            unsigned dflt = amiga_emulation_slots_for_cpus(sysconf(_SC_NPROCESSORS_ONLN));
            pid_t pid;
            int st;

            unsetenv("AMIGA_EMULATION_MAX");
            for (size_t i = 0; i < sizeof table / sizeof *table; i++)
                CHECK(amiga_emulation_slots_for_cpus(table[i].cpus) == table[i].slots);
            CHECK(dflt >= 1 && dflt <= AMIGA_EMULATION_SLOTS_LIMIT);
            CHECK(max_of(dir, "") == dflt);
            CHECK(max_of(dir, "6\n") == 6);
            CHECK(max_of(dir, " 2 ") == 2);
            CHECK(max_of(dir, "1") == 1);
            CHECK(max_of(dir, "64") == 64);
            CHECK(max_of(dir, "garbage\n") == dflt);
            CHECK(max_of(dir, "0\n") == dflt);
            CHECK(max_of(dir, "65") == dflt);
            CHECK(max_of(dir, "99999999999999999999999") == dflt);
            CHECK(max_of(dir, "-3") == dflt);
            CHECK(max_of(dir, "3 4") == dflt);
            CHECK(max_of(dir, "3x") == dflt);
            CHECK(max_of(dir, "\n") == dflt);
            memset(big, ' ', sizeof big - 2);
            big[sizeof big - 2] = '5';
            big[sizeof big - 1] = 0;
            CHECK(max_of(dir, big) == dflt);
            CHECK(amiga_emulation_slot_max("/nonexistent/dir/slots") == dflt);
            /* the environment wins, also 0 (no limit) */
            put_max(dir, "6");
            setenv("AMIGA_EMULATION_MAX", "3", 1);
            CHECK(amiga_emulation_slot_max(dir) == 3);
            setenv("AMIGA_EMULATION_MAX", "0", 1);
            CHECK(amiga_emulation_slot_max(dir) == 0);
            unsetenv("AMIGA_EMULATION_MAX");

            /* AUTO takes the file's limit: two slots, the third refused */
            put_max(dir, "2");
            a = amiga_emulation_slot(dir, AMIGA_EMULATION_SLOTS_AUTO, 0);
            b = amiga_emulation_slot(dir, AMIGA_EMULATION_SLOTS_AUTO, 0);
            CHECK(a >= 0 && b >= 0);
            CHECK(amiga_emulation_slot(dir, AMIGA_EMULATION_SLOTS_AUTO, 0) < 0);
            /* a run that waits gets a slot when the limit is raised while
               it waits (the child; alarm ends it if it never does) */
            pid = fork();
            if (pid == 0) {
                alarm(10);
                c = amiga_emulation_slot(dir, AMIGA_EMULATION_SLOTS_AUTO, 1);
                _exit(c >= 0 ? 0 : 1);
            }
            CHECK(pid > 0);
            nanosleep(&settle, nullptr);
            CHECK(pid > 0 && waitpid(pid, &st, WNOHANG) == 0);
            put_max(dir, "3");
            CHECK(pid > 0 && waitpid(pid, &st, 0) == pid && WIFEXITED(st)
                  && WEXITSTATUS(st) == 0);
            close(a);
            close(b);
            put_max(dir, "");
            if (saved) {
                setenv("AMIGA_EMULATION_MAX", saved, 1);
                free(saved);
            }
        }
        for (a = 0; a < 3; a++) {
            char lock[64];

            snprintf(lock, sizeof lock, "%s/slot-%d.lock", dir, a);
            remove(lock);
        }
        rmdir(dir);
    }

    /* the hard limit in amiga_emulation_start (XDG_RUNTIME_DIR and the
       limit of this test, `true` as Amiberry: no emulator, no ROM, no
       hardfile): a process with runs of its own gets no slot-less session
       but "no slot now"; one without waits for a slot */
    {
        static const struct amiga_emulation_option bare[] = {
            { "kickstart_rom_file", nullptr }, { "hardfile2", nullptr },
        };
        static const struct amiga_emulation_option nohdf[] = {
            { "hardfile2", "ro,DH0:/nonexistent/x.hdf,32,1,2,512,0,,uae0" },
        };
        char xdg[] = "/tmp/amiga-emulation-xdgtest-XXXXXX", slots[96], lock[128];
        char *oxdg = getenv("XDG_RUNTIME_DIR"), *omax = getenv("AMIGA_EMULATION_MAX");
        char *sxdg = oxdg ? strdup(oxdg) : nullptr, *smax = omax ? strdup(omax) : nullptr;
        struct amiga_emulation_params q = {};
        struct amiga_emulation *a, *b, *c;
        pid_t pid;
        int x, y, st;

        CHECK(mkdtemp(xdg) != nullptr);
        snprintf(slots, sizeof slots, "%s/amiga-emulation-slots", xdg);
        setenv("XDG_RUNTIME_DIR", xdg, 1);
        setenv("AMIGA_EMULATION_MAX", "2", 1);
        q.changes = bare;
        q.nchanges = 2;
        q.amiberry = "true";
        q.timeout = 10;

        a = amiga_emulation_start(&q, err, sizeof err);
        CHECK(a != nullptr && !amiga_emulation_no_slot());
        b = amiga_emulation_start(&q, err, sizeof err);
        CHECK(b != nullptr && !amiga_emulation_no_slot());
        /* both slots taken: the third fails at once, with EAGAIN */
        errno = 0;
        c = amiga_emulation_start(&q, err, sizeof err);
        CHECK(c == nullptr && errno == EAGAIN && amiga_emulation_no_slot());
        CHECK(c == nullptr && strstr(err, "no free emulator slot"));
        CHECK(amiga_emulation_slot(slots, 2, 0) < 0);
        amiga_emulation_free(c);
        /* another error stays one (not "no slot") */
        q.changes = nohdf;
        q.nchanges = 1;
        CHECK(amiga_emulation_start(&q, err, sizeof err) == nullptr && !amiga_emulation_no_slot());
        q.changes = bare;
        q.nchanges = 2;
        /* a freed run's slot is taken again */
        amiga_emulation_free(a);
        c = amiga_emulation_start(&q, err, sizeof err);
        CHECK(c != nullptr && !amiga_emulation_no_slot());
        amiga_emulation_free(b);
        amiga_emulation_free(c);

        /* without runs of its own: waits (the child) until a slot is
           freed; alarm ends it if it never gets one */
        x = amiga_emulation_slot(slots, 2, 0);
        y = amiga_emulation_slot(slots, 2, 0);
        CHECK(x >= 0 && y >= 0);
        pid = fork();
        if (pid == 0) {
            /* the copies of the parent's slots would hold their locks */
            close(x);
            close(y);
            alarm(10);
            a = amiga_emulation_start(&q, err, sizeof err);
            st = a != nullptr;
            amiga_emulation_free(a);
            _exit(st ? 0 : 1);
        }
        CHECK(pid > 0);
        nanosleep(&settle, nullptr);
        CHECK(pid > 0 && waitpid(pid, &st, WNOHANG) == 0);
        close(x);
        CHECK(pid > 0 && waitpid(pid, &st, 0) == pid && WIFEXITED(st)
              && WEXITSTATUS(st) == 0);
        close(y);

        if (sxdg)
            setenv("XDG_RUNTIME_DIR", sxdg, 1);
        else
            unsetenv("XDG_RUNTIME_DIR");
        if (smax)
            setenv("AMIGA_EMULATION_MAX", smax, 1);
        else
            unsetenv("AMIGA_EMULATION_MAX");
        free(sxdg);
        free(smax);
        for (x = 0; x < 2; x++) {
            snprintf(lock, sizeof lock, "%s/slot-%d.lock", slots, x);
            remove(lock);
        }
        rmdir(slots);
        rmdir(xdg);
    }

    /* no Amiberry in PATH: the start fails at once with a message naming it,
       errno is not EAGAIN (not "no slot"), and nothing is made: the work
       directory is not there.  With an executable of that name in PATH the
       start gets past this check (and fails for another reason). */
    {
        static const struct amiga_emulation_option nohdf[] = {
            { "kickstart_rom_file", nullptr },
            { "hardfile2", "ro,DH0:/nonexistent/x.hdf,32,1,2,512,0,,uae0" },
        };
        char dir[] = "/tmp/amiga-emulation-pathtest-XXXXXX", work[96], exe[96];
        char *opath = getenv("PATH"), *spath = opath ? strdup(opath) : nullptr;
        struct amiga_emulation_params q = {};
        FILE *f;

        CHECK(mkdtemp(dir) != nullptr);
        snprintf(work, sizeof work, "%s/work", dir);
        snprintf(exe, sizeof exe, "%s/amiberry", dir);
        setenv("PATH", dir, 1);
        q.work_dir = work;
        q.changes = nohdf;
        q.nchanges = 2;
        CHECK(amiga_emulation_start(&q, err, sizeof err) == nullptr
              && strstr(err, "amiberry not found in PATH") && !amiga_emulation_no_slot()
              && access(work, F_OK) != 0);
        q.amiberry = "no-such-amiberry";
        CHECK(amiga_emulation_start(&q, err, sizeof err) == nullptr
              && strstr(err, "no-such-amiberry not found in PATH") && access(work, F_OK) != 0);
        q.amiberry = nullptr;
        /* a file that is not executable does not count; an executable one does
           (the start then fails for another reason) */
        f = fopen(exe, "w");
        CHECK(f != nullptr);
        if (f)
            fclose(f);
        CHECK(amiga_emulation_start(&q, err, sizeof err) == nullptr
              && strstr(err, "amiberry not found in PATH"));
        CHECK(chmod(exe, 0755) == 0);
        CHECK(amiga_emulation_start(&q, err, sizeof err) == nullptr
              && err[0] && !strstr(err, "not found in PATH"));
        if (spath)
            setenv("PATH", spath, 1);
        else
            unsetenv("PATH");
        free(spath);
        remove(exe);
        {
            char cmd[160];

            snprintf(cmd, sizeof cmd, "rm -rf %s", dir);
            CHECK(system(cmd) == 0);
        }
    }

    /* the version check: what `amiberry --version` says; a session that
       boots with an older Amiberry from PATH ends as failed, not skipped */
    {
        static const struct {
            const char *line;
            int ok;
            const char *why;
        } cases[] = {
            { "echo 'Amiberry 8.6.0 (2026.12.19)'", 1, nullptr },
            { "echo 'Amiberry 8.10.1 (2027.05.01)'", 1, nullptr },
            { "echo 'Amiberry 9.0.0'; echo 'Copyright'", 1, nullptr },
            { "echo 'Amiberry 8.5.0 (2026.10.28)'", 0, "Amiberry 8.5.0 (2026.10.28) is too old" },
            { "echo 'Amiberry 7.9.0'", 0, "too old" },
            { "echo 'something else'", 0, "unreadable" },
            { "echo 'Amiberry 8.6.0'; exit 1", 0, "unreadable" },
            { ":", 0, "unreadable" },
        };
        static const struct amiga_emulation_option bare[] = {
            { "kickstart_rom_file", nullptr }, { "hardfile2", nullptr },
        };
        char dir[] = "/tmp/amiga-emulation-vertest-XXXXXX", exe[96], work[96], why[400];
        char *opath = getenv("PATH"), *oxdg = getenv("XDG_RUNTIME_DIR");
        std::string path = opath ? opath : "", xdg = oxdg ? oxdg : "";
        struct amiga_emulation_params q = {};
        struct amiga_emulation *e;

        CHECK(mkdtemp(dir) != nullptr);
        snprintf(exe, sizeof exe, "%s/amiberry", dir);
        snprintf(work, sizeof work, "%s/work", dir);
        for (const auto &c : cases) {
            FILE *f = fopen(exe, "w");

            CHECK(f != nullptr);
            if (!f)
                break;
            fprintf(f, "#!/bin/sh\n%s\n", c.line);
            fclose(f);
            CHECK(chmod(exe, 0755) == 0);
            why[0] = 0;
            CHECK((amiga_emulation_version_check(exe, why, sizeof why) == 0) == (c.ok != 0));
            CHECK((c.ok ? !why[0] : strstr(why, c.why) && strstr(why, AMIGA_EMULATION_AMIBERRY_MIN)));
        }
        CHECK(amiga_emulation_version_check("/nonexistent/amiberry", why, sizeof why) == -1);

        if (FILE *f = fopen(exe, "w")) {
            fprintf(f, "#!/bin/sh\necho 'Amiberry 8.5.0 (2026.10.28)'\n");
            fclose(f);
        }
        setenv("PATH", (std::string(dir) + ":" + path).c_str(), 1);
        setenv("XDG_RUNTIME_DIR", dir, 1);
        CHECK(mkdir(work, 0755) == 0);
        q.changes = bare;
        q.nchanges = 2;
        q.work_dir = work;
        q.timeout = 10;
        e = amiga_emulation_start(&q, err, sizeof err);
        CHECK(e != nullptr);
        if (e) {
            CHECK(amiga_emulation_join(e) == AMIGA_EMULATION_FAILED);
            char log[1000] = "";

            if (FILE *f = fopen((std::string(work) + "/snapshot.log").c_str(), "r")) {
                log[fread(log, 1, sizeof log - 1, f)] = 0;
                fclose(f);
            }
            CHECK(strstr(log, "Amiberry 8.5.0 (2026.10.28) is too old"));
            amiga_emulation_free(e);
        }
        if (opath)
            setenv("PATH", path.c_str(), 1);
        else
            unsetenv("PATH");
        if (oxdg)
            setenv("XDG_RUNTIME_DIR", xdg.c_str(), 1);
        else
            unsetenv("XDG_RUNTIME_DIR");
        CHECK(system((std::string("rm -rf ") + dir).c_str()) == 0);
    }

    /* the ROM check: missing, plain, encrypted without and with rom.key
       (beside the real file, not beside a link to it) */
    {
        char dir[] = "/tmp/amiga-emulation-romtest-XXXXXX";
        char plain[96], enc[96], key[96], sub[96], link[96];
        FILE *f;

        CHECK(mkdtemp(dir) != nullptr);
        snprintf(plain, sizeof plain, "%s/plain.rom", dir);
        snprintf(enc, sizeof enc, "%s/enc.rom", dir);
        snprintf(key, sizeof key, "%s/rom.key", dir);
        snprintf(sub, sizeof sub, "%s/sub", dir);
        snprintf(link, sizeof link, "%s/sub/enc.rom", dir);
        CHECK(amiga_emulation_check_rom(plain, err, sizeof err) == -1 && strstr(err, "missing"));
        if ((f = fopen(plain, "wb")) != nullptr) {
            fputs("\x11\x11\x4e\xf9 a plain ROM", f);
            fclose(f);
        }
        if ((f = fopen(enc, "wb")) != nullptr) {
            fputs("AMIROMTYPE1 encrypted", f);
            fclose(f);
        }
        CHECK(amiga_emulation_check_rom(plain, err, sizeof err) == 0);
        CHECK(amiga_emulation_check_rom(enc, err, sizeof err) == -1 && strstr(err, "rom.key"));
        CHECK(mkdir(sub, 0700) == 0 && symlink(enc, link) == 0);
        if ((f = fopen(key, "wb")) != nullptr)
            fclose(f);
        CHECK(amiga_emulation_check_rom(enc, err, sizeof err) == 0);
        CHECK(amiga_emulation_check_rom(link, err, sizeof err) == 0);
        remove(key);
        CHECK(amiga_emulation_check_rom(link, err, sizeof err) == -1);
        remove(link);
        rmdir(sub);
        remove(plain);
        remove(enc);
        rmdir(dir);
    }

    snapshot_config();
    snapshot_key();
    snapshot_config_id();
    env_changes();
    snapshot_drop_stale();
    snapshot_prune();
    snapshot_purge();
    snapshot_marks();
    cpu_halted();
    hang_check();

    /* the names of the @stat lines (tools/lib/teststats/statline.h) */
    CHECK(!strcmp(amiga_emulation_snapshot_use_name(AMIGA_EMULATION_SNAP_COLD), "cold"));
    CHECK(!strcmp(amiga_emulation_snapshot_use_name(AMIGA_EMULATION_SNAP_RESTORED), "restored"));
    CHECK(!strcmp(amiga_emulation_snapshot_use_name(AMIGA_EMULATION_SNAP_FIRST_SAVE),
                  "first-save"));
    CHECK(!strcmp(amiga_emulation_snapshot_use_name(AMIGA_EMULATION_SNAP_FALLBACK), "fallback"));
    CHECK(!strcmp(amiga_emulation_snapshot_use_name(AMIGA_EMULATION_SNAP_SINGLE), "single"));

}

/* a recorded reply of Amiberry 8.5 (tools/tests/data/amiga_emulation, the
   probe of change crash-detection), without its newline */
static std::string reply(const char *name)
{
    std::string path = std::string(AMIGA_EMULATION_REPLIES) + "/" + name, text;
    FILE *f = fopen(path.c_str(), "rb");
    char buf[4096];
    size_t n;

    REQUIRE(f != nullptr);
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        text.append(buf, n);
    fclose(f);
    while (!text.empty() && (text.back() == '\n' || text.back() == '\r'))
        text.pop_back();
    return text;
}

TEST_CASE("amiga_emulation: the crash check's replies and rules", "[amiga_emulation]")
{
    unsigned v = 0;
    unsigned long pc = 0, val = 0, code = 0, task = 0;
    struct amiga_emulation_exception x;

    /* DEBUG_STATUS: running, stopped at an exception (the a1200's division
       by zero, the a500's address error and its boot's CPU detection, the
       a500-204's), stopped otherwise */
    CHECK(amiga_emulation_debug_status(reply("debug_status_running.txt").c_str(), &v, &pc) == 0);
    CHECK(amiga_emulation_debug_status(reply("debug_status_a1200_div0.txt").c_str(), &v, &pc) == 1);
    CHECK((v == 5 && pc == 0x40026782ul));
    CHECK(amiga_emulation_debug_status(reply("debug_status_a500_address_error.txt").c_str(), &v, &pc) == 1);
    CHECK((v == 3 && pc == 0x00C169E0ul));
    CHECK(amiga_emulation_debug_status(reply("debug_status_a500_boot.txt").c_str(), &v, nullptr) == 1);
    CHECK(v == 4);
    CHECK(amiga_emulation_debug_status(reply("debug_status_a500_204_boot.txt").c_str(), nullptr, &pc) == 1);
    CHECK(pc == 0x00F80B4Cul);
    CHECK(amiga_emulation_debug_status("OK\tactive=1\tstopped=1\tdebugging=1\texception_debugging=0"
                                       "\treason=T05breakpoint:1;", &v, &pc) == 2);
    /* broken: refused, never a stop at an exception */
    {
        static const char *const bad[] = {
            nullptr, "", "OK", "ERROR\tno", "OK\tactive=1\tstopped=7\treason=",
            "OK\tactive=1\tstopped=1",                                         /* no reason */
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:",            /* cut */
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:05",          /* cut */
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:05;winuae-faultpc:",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:5x;winuae-faultpc:40026782;",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:05;winuae-faultpc:4002678G;",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:05;winuae-faultpc:140026782;",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:05;winuae-fault:40026782;",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:00;winuae-faultpc:40026782;",
            "OK\tactive=1\tstopped=1\treason=T08winuae-exception:100;winuae-faultpc:40026782;",
        };

        for (const char *b : bad)
            CHECK(amiga_emulation_debug_status(b, &v, &pc) == -1);
    }

    /* MONITOR exception: vector, PC, the SR at the fault, the fault address */
    CHECK(amiga_emulation_parse_exception(reply("exception_a1200_div0.txt").c_str(), &x) == 0);
    CHECK((x.vector == 5 && x.pc == 0x40026782ul && x.sr == 0x0002 && !x.has_fault_address));
    CHECK(amiga_emulation_parse_exception(reply("exception_a500_address_error.txt").c_str(), &x) == 0);
    CHECK((x.vector == 3 && x.pc == 0x00C169E0ul && x.sr == 0 && x.has_fault_address && x.fault_address == 1));
    CHECK(amiga_emulation_parse_exception(reply("exception_a500_boot.txt").c_str(), &x) == 0);
    CHECK((x.vector == 4 && x.sr == 0x2704 && !x.has_fault_address));
    CHECK(amiga_emulation_parse_exception(reply("exception_a500_204_boot.txt").c_str(), &x) == 0);
    CHECK((x.vector == 4 && x.pc == 0x00F80B4Cul && x.sr == 0x2704));
    CHECK(amiga_emulation_parse_exception(reply("exception_none.txt").c_str(), &x) == -1);
    {
        std::string good = reply("exception_a500_address_error.txt");
        auto edit = [&](const char *from, const char *to) {
            std::string s = good;
            size_t at = s.find(from);

            REQUIRE(at != std::string::npos);
            return s.replace(at, strlen(from), to);
        };
        const std::string bad[] = {
            good.substr(0, good.size() / 2),                            /* cut */
            good.substr(0, good.find("\"memory_fault\"")),              /* cut before the fault */
            edit("\"vector\":3", "\"vektor\":3"),                       /* wrong field */
            edit("\"vector\":3", "\"vector\":-3"),
            edit("\"vector\":3", "\"vector\":0x3"),
            edit("\"instruction_pc\":12675552", "\"instruction_pc\":99999999999"),
            edit("\"registers\":[1,", "\"registers\":[x1,"),           /* garbage */
            edit(",0,12675556]", "]"),                                 /* no SR */
            edit(",0,12675556]", ",0,12675556,1]"),                    /* 19 registers */
            edit(",0,12675556]", ",65536,12675556]"),                  /* SR beyond 16 bits */
            edit("{\"address\":1,", "{\"adress\":1,"),
            edit("OK\t", "ERROR\t"),
        };

        for (const std::string &b : bad)
            CHECK(amiga_emulation_parse_exception(b.c_str(), &x) == -1);
        CHECK(amiga_emulation_parse_exception(nullptr, &x) == -1);
    }

    /* READ_MEM */
    CHECK((amiga_emulation_parse_read_mem(reply("read_mem_long.txt").c_str(), &val) == 0 && val == 0x40000830ul));
    CHECK((amiga_emulation_parse_read_mem("OK\t4294967295", &val) == 0 && val == 0xFFFFFFFFul));
    CHECK(amiga_emulation_parse_read_mem("OK\t4294967296", &val) == -1);
    CHECK(amiga_emulation_parse_read_mem("OK\t12ab", &val) == -1);
    CHECK(amiga_emulation_parse_read_mem("OK\t", &val) == -1);
    CHECK(amiga_emulation_parse_read_mem("OK", &val) == -1);
    CHECK(amiga_emulation_parse_read_mem("ERROR\tbad address", &val) == -1);

    /* the arming's replies: the mask set, refused (not paused, a bad mask,
       an Amiberry without it) */
    CHECK(reply("mask_armed.txt") == "OK");
    CHECK(reply("pause.txt") == "OK");
    CHECK(reply("resume.txt") == "OK");
    CHECK(!strncmp(reply("mask_unpaused.txt").c_str(), "ERROR\t", 6));
    CHECK(!strncmp(reply("mask_refused.txt").c_str(), "ERROR\t", 6));
    CHECK(!strncmp(reply("mask_unknown.txt").c_str(), "ERROR\t", 6));
    CHECK(!strncmp(reply("debug_continue.txt").c_str(), "OK\t", 3));

    /* untrapped: supervisor mode, or the task's trap code in ROM or not
       read; a trap code in RAM is the program's */
    CHECK(amiga_emulation_exception_untrapped(0x2704, 1, 0x00C10000ul) == 1);
    CHECK(amiga_emulation_exception_untrapped(0x0002, 1, 0x00F9FAB6ul) == 1);     /* 3.1, dos */
    CHECK(amiga_emulation_exception_untrapped(0x0000, 1, 0x00FF4734ul) == 1);     /* 1.3 */
    CHECK(amiga_emulation_exception_untrapped(0x0000, 0, 0) == 1);
    CHECK(amiga_emulation_exception_untrapped(0x0000, 1, 0x00C16A38ul) == 0);
    CHECK(amiga_emulation_exception_untrapped(0x0010, 1, 0x40026800ul) == 0);
    CHECK(amiga_emulation_exception_untrapped(0x0000, 1, 0x01000000ul) == 0);
    CHECK(amiga_emulation_exception_untrapped(0x0000, 1, 0) == 1);               /* no trap code */
    CHECK(amiga_emulation_exception_untrapped(0x0000, 1, 0x00C16A39ul) == 1);     /* odd */

    /* alerts against the words at the job's start (as the probe saw them) */
    {
        const struct amiga_emulation_alert_words base = { 0xFFFFFFFFul, 0, 0, 0, 0 };
        struct amiga_emulation_alert_words w = base;

        CHECK(amiga_emulation_alert_check(&base, &w, &code, &task) == AMIGA_EMULATION_ALERT_NONE);
        /* "HELP" is there, the code not yet */
        w = { 0xFFFFFFFFul, 0, AMIGA_EMULATION_ALERT_HELP, 0, 0 };
        CHECK(amiga_emulation_alert_check(&base, &w, &code, &task) == AMIGA_EMULATION_ALERT_NONE);
        /* 3.1: "HELP" at 0 on the way through the reset, then LastAlert */
        w = { 0xFFFFFFFFul, 0, AMIGA_EMULATION_ALERT_HELP, 0x81000005ul, 0x40010AF0ul };
        CHECK(amiga_emulation_alert_check(&base, &w, &code, &task) == AMIGA_EMULATION_ALERT_DEADEND);
        CHECK((code == 0x81000005ul && task == 0x40010AF0ul));
        w = { 0x81000005ul, 0x40010AF0ul, 0, 0, 0 };
        CHECK(amiga_emulation_alert_check(&base, &w, &code, &task) == AMIGA_EMULATION_ALERT_DEADEND);
        /* 1.3's bare vector */
        w = { 0x00000003ul, 0x00C071D0ul, 0, 0, 0 };
        CHECK(amiga_emulation_alert_check(&base, &w, &code, nullptr) == AMIGA_EMULATION_ALERT_DEADEND);
        CHECK(code == 3);
        /* recoverable */
        w = { 0x0100000Ful, 0x40010AF0ul, AMIGA_EMULATION_ALERT_HELP, 0x0100000Ful, 0x40010AF0ul };
        CHECK(amiga_emulation_alert_check(&base, &w, &code, nullptr) == AMIGA_EMULATION_ALERT_RECOVERABLE);
        CHECK(code == 0x0100000Ful);
        /* an alert from before the job (a restored state that holds one) */
        {
            const struct amiga_emulation_alert_words old = { 0x81000005ul, 0x40010AF0ul, 0, 0, 0 };

            w = old;
            CHECK(amiga_emulation_alert_check(&old, &w, &code, &task) == AMIGA_EMULATION_ALERT_NONE);
            /* exec cleared it after the guru: no new alert */
            w = { 0xFFFFFFFFul, 0x40010AF0ul, 0, 0, 0 };
            CHECK(amiga_emulation_alert_check(&old, &w, &code, &task) == AMIGA_EMULATION_ALERT_NONE);
        }
        CHECK(amiga_emulation_alert_check(nullptr, &w, &code, &task) == AMIGA_EMULATION_ALERT_NONE);
    }

    /* the state's name */
    CHECK(!strcmp(amiga_emulation_status_name(AMIGA_EMULATION_CRASH), "crash"));
}
