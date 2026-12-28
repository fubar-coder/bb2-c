/*
 * hdftool info, list, cat, check, edit, create - read, adapt and write
 * AmigaDOS hardfiles (see hdf.h): the setup of the emulator's Workbench
 * hardfiles from Amiga Forever (cmake/setup-amiga-forever.cmake,
 * AMIGA-EMULATION-SETUP.md) and the floppy images of the release
 * (cmake/release.cmake).
 *
 *   hdftool info IMAGE
 *   hdftool list IMAGE [DIR]
 *   hdftool cat IMAGE PATH
 *   hdftool check IMAGE
 *   hdftool edit IN OUT [--partition] OP...
 *     --write PATH TEXT     write a file (create or replace)
 *     --write-hex PATH HEX  the same, the contents as hexadecimal digits
 *     --replace PATH OLD NEW  replace text that occurs exactly once
 *     --copy FROM TO        copy a file inside the image
 *   hdftool create [--volume NAME] [--days N] OUT OP...
 *     --mkdir PATH          make a directory
 *     --put PATH HOSTFILE   write a file with the contents of a host file
 *
 * edit applies the operations in memory, in the order given, checks the
 * file system and only then writes OUT, which must not exist (never
 * overwritten); --partition writes only the partition, a raw image
 * without the RDB.  create formats an OFS DD floppy (DOS\0, 1760 blocks,
 * no boot code) and does the same; operations that need more blocks than
 * the floppy has are refused before any is applied, with the number of
 * blocks missing.
 */
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <memory>
#include <string>
#include <vector>
#include "cli.hpp"
extern "C" {
#include "hdf.h"
}
#include "cmds.h"

static uint8_t *load(const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    uint8_t *buf = NULL;
    long n;

    if (!f || fseek(f, 0, SEEK_END) || (n = ftell(f)) < 0 || fseek(f, 0, SEEK_SET)) {
        fprintf(stderr, "hdftool: %s: %s\n", path, strerror(errno));
        if (f)
            fclose(f);
        return NULL;
    }
    buf = (uint8_t *)malloc(n ? (size_t)n : 1);
    if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) {
        fprintf(stderr, "hdftool: %s: cannot read\n", path);
        free(buf);
        fclose(f);
        return NULL;
    }
    fclose(f);
    *size = (size_t)n;
    return buf;
}

/* OUT, created new (O_EXCL); removed again if it cannot be written whole */
static int save(const char *path, const uint8_t *data, size_t size)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0644);
    size_t done = 0;
    ssize_t w;

    if (fd < 0) {
        fprintf(stderr, "hdftool: %s: %s\n", path, strerror(errno));
        return -1;
    }
    while (done < size) {
        w = write(fd, data + done, size - done);
        if (w <= 0) {
            fprintf(stderr, "hdftool: %s: %s\n", path, strerror(errno));
            close(fd);
            unlink(path);
            return -1;
        }
        done += (size_t)w;
    }
    if (close(fd)) {
        fprintf(stderr, "hdftool: %s: %s\n", path, strerror(errno));
        unlink(path);
        return -1;
    }
    return 0;
}

/* the operations of SUB in the order given, then the check and OUT */
static int edit(struct hdf *h, const CLI::App &sub, const char *out, int partition)
{
    char err[300];
    int r;

    for (const cli::occurrence &oc : cli::occurrences(sub)) {
        const std::string op = oc.option->get_name();
        const std::vector<std::string> &v = oc.values;

        if (op == "--write")
            r = hdf_write(h, v[0].c_str(), v[1].c_str(), v[1].size(), err, sizeof err);
        else if (op == "--write-hex")
            r = hdf_write_hex(h, v[0].c_str(), v[1].c_str(), err, sizeof err);
        else if (op == "--replace")
            r = hdf_replace(h, v[0].c_str(), v[1].c_str(), v[2].c_str(), err, sizeof err);
        else if (op == "--copy")
            r = hdf_copy(h, v[0].c_str(), v[1].c_str(), err, sizeof err);
        else
            continue;
        if (r) {
            fprintf(stderr, "hdftool: %s\n", err);
            return 1;
        }
    }
    if (hdf_check(h, err, sizeof err)) {
        fprintf(stderr, "hdftool: after the changes: %s\n", err);
        return 1;
    }
    if (partition)
        r = save(out, h->data + h->offset, (size_t)h->nblocks * HDF_BLOCK);
    else
        r = save(out, h->data, h->size);
    return r ? 1 : 0;
}

/* the subcommands: what they do with the opened image */
enum which { INFO, LIST, CAT, CHECK, EDIT, CREATE };

struct options {
    std::string image, arg, out, volume = "Empty";
    bool partition = false;
    uint32_t days = 0;
    std::vector<std::string> write, write_hex, replace, copy, mkdir, put;
};

/* blocks of a DD floppy (880 KB) */
enum { FLOPPY_BLOCKS = 1760 };

/* create: a formatted floppy, the operations of SUB in the order given
   (after a check that they fit), the check and OUT */
static int create(const CLI::App &sub, const options &o)
{
    std::vector<std::vector<uint8_t>> files;
    std::vector<uint8_t> img((size_t)FLOPPY_BLOCKS * HDF_BLOCK);
    const char *out = o.out.c_str();
    char err[300];
    struct hdf h;
    uint64_t need = 0;
    uint32_t avail;
    size_t k = 0;
    int r = 1;

    if (access(out, F_OK) == 0) {
        fprintf(stderr, "hdftool: %s: exists\n", out);
        return 1;
    }
    if (hdf_format(img.data(), img.size(), 0x444F5300u, o.volume.c_str(), o.days, err, sizeof err)) {
        fprintf(stderr, "hdftool: %s: %s\n", out, err);
        return 1;
    }
    if (hdf_open(&h, img.data(), img.size(), err, sizeof err)) {
        fprintf(stderr, "hdftool: %s: %s\n", out, err);
        return 1;
    }
    /* the host files read, the blocks of all operations counted */
    for (const cli::occurrence &oc : cli::occurrences(sub)) {
        const std::string op = oc.option->get_name();

        if (op == "--mkdir") {
            need++;
        } else if (op == "--put") {
            size_t size;
            uint8_t *buf = load(oc.values[1].c_str(), &size);

            if (!buf)
                goto out;
            files.emplace_back(buf, buf + size);
            free(buf);
            need += hdf_blocks_for(&h, size);
        }
    }
    avail = hdf_free_blocks(&h);
    if (need > avail) {
        fprintf(stderr,
                "hdftool: %s: volume %s: the files and directories need %llu blocks, the floppy "
                "has %u free: %llu blocks missing\n",
                out, o.volume.c_str(), (unsigned long long)need, avail,
                (unsigned long long)(need - avail));
        goto out;
    }
    for (const cli::occurrence &oc : cli::occurrences(sub)) {
        const std::string op = oc.option->get_name();
        const std::vector<std::string> &v = oc.values;

        if (op == "--mkdir") {
            r = hdf_mkdir(&h, v[0].c_str(), err, sizeof err);
        } else if (op == "--put") {
            const std::vector<uint8_t> &f = files[k++];

            r = hdf_write(&h, v[0].c_str(), f.data(), f.size(), err, sizeof err);
        } else {
            continue;
        }
        if (r) {
            fprintf(stderr, "hdftool: %s: %s\n", out, err);
            r = 1;
            goto out;
        }
    }
    if (hdf_check(&h, err, sizeof err)) {
        fprintf(stderr, "hdftool: %s: after the operations: %s\n", out, err);
        r = 1;
        goto out;
    }
    printf("%s: volume %s, %u blocks free\n", out, o.volume.c_str(), hdf_free_blocks(&h));
    r = save(out, img.data(), img.size()) ? 1 : 0;
out:
    hdf_close(&h);
    return r;
}

static int run(const CLI::App &sub, enum which w, const options &o)
{
    struct hdf h;
    char err[300], name[HDF_NAMEMAX + 2];
    const char *image = o.image.c_str();
    uint8_t *img, *buf;
    size_t size, len;
    int r = 1;

    if (w == CREATE)
        return create(sub, o);
    if (!(img = load(image, &size)))
        return 1;
    if (hdf_open(&h, img, size, err, sizeof err)) {
        fprintf(stderr, "hdftool: %s: %s\n", image, err);
        free(img);
        return 1;
    }
    switch (w) {
    case INFO:
        hdf_volume_name(&h, name);
        printf("%s%s%s DOS\\%u blocks %u reserved %u offset %zu root %u free %u volume %s\n",
               h.rdb ? "rdb" : "raw", h.rdb ? " " : "", h.partname, h.dostype & 0xFF, h.nblocks,
               h.reserved, h.offset, h.root, hdf_free_blocks(&h), name);
        r = 0;
        break;
    case CHECK:
        r = hdf_check(&h, err, sizeof err) != 0;
        if (r)
            fprintf(stderr, "hdftool: %s: %s\n", image, err);
        break;
    case LIST:
        r = hdf_list(&h, o.arg.c_str(), stdout, err, sizeof err) != 0;
        if (r)
            fprintf(stderr, "hdftool: %s\n", err);
        break;
    case CAT:
        if (hdf_read(&h, o.arg.c_str(), &buf, &len, err, sizeof err)) {
            fprintf(stderr, "hdftool: %s\n", err);
        } else {
            r = fwrite(buf, 1, len, stdout) != len;
            free(buf);
        }
        break;
    case EDIT:
        r = edit(&h, sub, o.out.c_str(), o.partition);
        break;
    case CREATE:                        /* handled above */
        break;
    }
    hdf_close(&h);
    free(img);
    return r;
}

/* the subcommand NAME on IMAGE */
static CLI::App *add(CLI::App &app, int &status, enum which w, const char *name, const char *description,
                     const char *image)
{
    auto o = std::make_shared<options>();
    CLI::App *sub = app.add_subcommand(name, description);

    if (w != CREATE)
        sub->add_option(w == EDIT ? "IN" : "IMAGE", o->image, image)->required();
    if (w == LIST)
        sub->add_option("DIR", o->arg, "the directory, from the root (default: the root)");
    if (w == CAT)
        sub->add_option("PATH", o->arg, "the file, from the root")->required();
    if (w == EDIT) {
        sub->add_option("OUT", o->out, "the image written; it must not exist")->required();
        sub->add_flag("--partition", o->partition, "write only the partition, a raw image without the RDB");
        cli::add_repeated(*sub, "--write", o->write, 2, "write a file (create or replace)")
            ->type_name("PATH TEXT");
        cli::add_repeated(*sub, "--write-hex", o->write_hex, 2, "the same, the contents as hexadecimal digits")
            ->type_name("PATH HEX");
        cli::add_repeated(*sub, "--replace", o->replace, 3, "replace text that occurs exactly once")
            ->type_name("PATH OLD NEW");
        cli::add_repeated(*sub, "--copy", o->copy, 2, "copy a file inside the image")->type_name("FROM TO");
    }
    if (w == CREATE) {
        sub->add_option("OUT", o->out, "the image written; it must not exist")->required();
        sub->add_option("--volume", o->volume, "the volume name (default Empty)")->type_name("NAME");
        sub->add_option("--days", o->days, "the date of the volume and of everything in it, in days since "
                        "1978-01-01 (default 0)")
            ->type_name("N");
        cli::add_repeated(*sub, "--mkdir", o->mkdir, 1, "make a directory")->type_name("PATH");
        cli::add_repeated(*sub, "--put", o->put, 2, "write a file with the contents of HOSTFILE")
            ->type_name("PATH HOSTFILE");
    }
    sub->callback([sub, w, o, &status] { status = run(*sub, w, *o); });
    return sub;
}

void cmd_info(CLI::App &app, int &status)
{
    add(app, status, INFO, "info", "one line about the image: RDB or raw, dostype, blocks, volume", "the hardfile")
        ->footer("rdb NAME or raw, the dostype, the number of blocks, the reserved blocks, the "
                 "byte offset of the partition, the root block, the free blocks and the volume "
                 "name. Exit status 0, 1 the image cannot be read or is no hardfile it knows, 2 "
                 "usage error.");
}

void cmd_list(CLI::App &app, int &status)
{
    add(app, status, LIST, "list", "a directory of the image, one entry per line", "the hardfile")
        ->footer("In hash table order, NAME SIZE for a file, NAME/ for a directory. Exit status "
                 "0, 1 the image cannot be read or is no hardfile it knows, or DIR is no "
                 "directory, 2 usage error.");
}

void cmd_cat(CLI::App &app, int &status)
{
    add(app, status, CAT, "cat", "a file of the image to stdout", "the hardfile")
        ->footer("Exit status 0, 1 the image cannot be read or is no hardfile it knows, or PATH "
                 "is no file, 2 usage error.");
}

void cmd_check(CLI::App &app, int &status)
{
    add(app, status, CHECK, "check", "the file system of the image", "the hardfile")
        ->footer("Checksums and types of all blocks reachable from the root, no block used "
                 "twice, every used block allocated in the bitmap and every allocated block "
                 "used. Exit status 0, 1 the image cannot be read or the check fails, 2 usage "
                 "error.");
}

void cmd_edit(CLI::App &app, int &status)
{
    add(app, status, EDIT, "edit", "the operations applied to the image IN, the result checked and written to OUT",
        "the hardfile")
        ->footer("The operations are applied in memory in the order given; then the file system "
                 "is checked and OUT written, which must not exist (it is never overwritten). "
                 "Exit status 0, 1 IN cannot be read, an operation or the check fails, OUT exists "
                 "or cannot be written, 2 usage error.");
}

void cmd_create(CLI::App &app, int &status)
{
    add(app, status, CREATE, "create", "a new OFS floppy image (880 KB) with directories and host files", NULL)
        ->footer("The image is an ADF: DOS\\0, 1760 blocks, no boot code. The operations are applied "
                 "in the order given, after a check that they fit; then the file system is checked "
                 "and OUT written, which must not exist (it is never overwritten). No host clock: "
                 "everything has the date of --days. Exit status 0, 1 a HOSTFILE cannot be read, "
                 "the floppy is too small (the blocks missing are named), an operation or the check "
                 "fails, OUT exists or cannot be written, 2 usage error.");
}
