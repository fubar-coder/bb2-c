// test_hdf - AmigaDOS hardfiles (tools/lib/hdf): images formatted in
// memory (raw and inside a Rigid Disk Block), files written, replaced,
// copied and read back in all four DOS types, directories, the layout of a
// DD floppy, the checks, and broken, full or unsupported images that must
// be refused.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <snitch/snitch.hpp>
extern "C" {
#include "hdf.h"
}

#define DOS(n) (0x444F5300u | (n))

static uint32_t rd(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static void wr(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

/* the checksum long at off over n longs */
static void sum(uint8_t *b, size_t nlongs, size_t off)
{
    uint32_t s = 0;
    size_t i;

    wr(b + off, 0);
    for (i = 0; i < nlongs; i++)
        s += rd(b + i * 4);
    wr(b + off, (uint32_t)-s);
}

static uint8_t *formatted(size_t blocks, uint32_t dostype)
{
    uint8_t *img = static_cast<uint8_t *>(malloc(blocks * HDF_BLOCK));
    char err[200];

    REQUIRE(img != NULL);
    CHECK(hdf_format(img, blocks * HDF_BLOCK, dostype, "Test", 17000, err, sizeof err) == 0);
    return img;
}

static uint8_t *pattern(size_t n, unsigned seed)
{
    uint8_t *p = static_cast<uint8_t *>(malloc(n ? n : 1));
    size_t i;

    REQUIRE(p != NULL);
    for (i = 0; i < n; i++)
        p[i] = (uint8_t)(i * 7 + seed + i / 251);
    return p;
}

static int reads(struct hdf *h, const char *path, const uint8_t *want, size_t n)
{
    uint8_t *got;
    size_t len;
    char err[200];
    int ok;

    if (hdf_read(h, path, &got, &len, err, sizeof err)) {
        fprintf(stderr, "read %s: %s\n", path, err);
        return 0;
    }
    ok = len == n && !memcmp(got, want, n) && got[n] == 0;
    free(got);
    return ok;
}

/* writing, replacing, reading in one DOS type */
static void files(uint32_t dostype)
{
    size_t blocks = 400, sizes[] = { 0, 1, 488, 489, 512, 513, 72 * 512 + 1, 150 * 512 + 3, 10 };
    uint8_t *img = formatted(blocks, dostype), *data;
    struct hdf h;
    char err[200];
    uint32_t free0;
    size_t i;

    REQUIRE(hdf_open(&h, img, blocks * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(!h.rdb && h.reserved == 2 && h.nblocks == blocks && h.root == 200);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    free0 = hdf_free_blocks(&h);
    CHECK(free0 == blocks - 2 - 2);
    for (i = 0; i < sizeof sizes / sizeof sizes[0]; i++) {
        data = pattern(sizes[i], (unsigned)i);
        CHECK(hdf_write(&h, "Data", data, sizes[i], err, sizeof err) == 0);
        CHECK(reads(&h, "data", data, sizes[i]));
        CHECK(reads(&h, "/DATA", data, sizes[i]));
        INFO("DOS\\", dostype & 0xFF, ", ", sizes[i], " bytes: ", static_cast<const char *>(err));
        CHECK(hdf_check(&h, err, sizeof err) == 0);
        free(data);
    }
    /* 10 bytes left: one header and one data block */
    CHECK(hdf_free_blocks(&h) == free0 - 2);
    /* a second file, a copy of it, replacing text */
    CHECK(hdf_write(&h, "Text", "one two three", 13, err, sizeof err) == 0);
    CHECK(hdf_copy(&h, "Text", "Copy", err, sizeof err) == 0);
    CHECK(hdf_replace(&h, "Copy", "two", "2", err, sizeof err) == 0);
    CHECK(reads(&h, "Copy", (const uint8_t *)"one 2 three", 11));
    CHECK(reads(&h, "Text", (const uint8_t *)"one two three", 13));
    CHECK(hdf_replace(&h, "Copy", "two", "x", err, sizeof err) == -1 && strstr(err, "not"));
    CHECK(hdf_write(&h, "Copy", "aa aa", 5, err, sizeof err) == 0);
    CHECK(hdf_replace(&h, "Copy", "aa", "b", err, sizeof err) == -1
          && strstr(err, "more than once"));
    CHECK(hdf_replace(&h, "Copy", "", "b", err, sizeof err) == -1);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    /* paths that do not work */
    CHECK(hdf_read(&h, "None", &data, &i, err, sizeof err) == -1 && strstr(err, "not found"));
    CHECK(hdf_write(&h, "None/x", "x", 1, err, sizeof err) == -1 && strstr(err, "not found"));
    CHECK(hdf_write(&h, "Text/x", "x", 1, err, sizeof err) == -1 && strstr(err, "no directory"));
    CHECK(hdf_read(&h, "", &data, &i, err, sizeof err) == -1 && strstr(err, "not a file"));
    CHECK(hdf_write(&h, "a234567890123456789012345678901", "x", 1, err, sizeof err) == -1
          && strstr(err, "bad name"));
    CHECK(hdf_write(&h, "a:b", "x", 1, err, sizeof err) == -1 && strstr(err, "bad name"));
    /* no room: refused before anything changes */
    free0 = hdf_free_blocks(&h);
    data = pattern(blocks * HDF_BLOCK, 1);
    CHECK(hdf_write(&h, "Data", data, blocks * HDF_BLOCK, err, sizeof err) == -1
          && strstr(err, "no room"));
    CHECK(hdf_free_blocks(&h) == free0);
    free(data);
    data = pattern(10, 8);                              /* still the 10 bytes */
    CHECK(reads(&h, "Data", data, 10));
    free(data);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    hdf_close(&h);
    free(img);
}

/* names: case-insensitive; the international DOS types also for Latin-1 */
TEST_CASE("hdf: names", "[hdf]")
{
    uint8_t *img;
    struct hdf h;
    char err[200], vol[HDF_NAMEMAX + 2];
    uint8_t *got;
    size_t len;
    int international;

    for (international = 0; international < 2; international++) {
        img = formatted(100, DOS(international ? 3 : 1));
        REQUIRE(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == 0);
        hdf_volume_name(&h, vol);
        CHECK(!strcmp(vol, "Test"));
        CHECK(hdf_write(&h, "caf\xe9", "x", 1, err, sizeof err) == 0);
        REQUIRE(hdf_read(&h, "CAF\xc9", &got, &len, err, sizeof err) == (international ? 0 : -1));
        if (international)
            free(got);
        REQUIRE(hdf_read(&h, "CAF\xe9", &got, &len, err, sizeof err) == 0);
        free(got);
        hdf_close(&h);
        free(img);
    }
}

/* a copy keeps the date and the protection bits; a new file has its
   directory's date; the same changes give the same bytes */
TEST_CASE("hdf: dates", "[hdf]")
{
    uint8_t *a = formatted(100, DOS(1)), *b = formatted(100, DOS(1)), *hb;
    struct hdf h;
    char err[200];
    uint32_t n;
    int k;

    for (k = 0; k < 2; k++) {
        REQUIRE(hdf_open(&h, k ? b : a, 100 * HDF_BLOCK, err, sizeof err) == 0);
        CHECK(hdf_write(&h, "S", "first", 5, err, sizeof err) == 0);
        CHECK(hdf_copy(&h, "S", "T", err, sizeof err) == 0);
        CHECK(hdf_write(&h, "S", "second", 6, err, sizeof err) == 0);
        hdf_close(&h);
    }
    CHECK(!memcmp(a, b, 100 * HDF_BLOCK));
    /* the headers: after the root (50) and its bitmap (51), each followed
       by its data block (S's new one takes the freed block again) */
    for (n = 52; n < 56; n += 2) {
        hb = a + n * HDF_BLOCK;
        CHECK(rd(hb) == 2 && rd(hb + 420) == 17000);
    }
    /* change S's date and protection by hand: T copies them */
    hb = a + 52 * HDF_BLOCK;
    wr(hb + 420, 12345);
    wr(hb + 320, 0x0F);
    sum(hb, 128, 20);
    REQUIRE(hdf_open(&h, a, 100 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_copy(&h, "S", "U", err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    hdf_close(&h);
    hb = a + 56 * HDF_BLOCK;
    CHECK(rd(hb) == 2 && hb[433] == 'U' && rd(hb + 420) == 12345 && rd(hb + 320) == 0x0F);
    free(a);
    free(b);
}

/* an RDB image: RDSK in block 0, PART in block 1, the partition from
   cylinder 2 (cylinders of 4 blocks) */
static uint8_t *rdb_image(size_t *size, uint32_t dostype)
{
    size_t cyls = 40, blocks = cyls * 4;
    uint8_t *img = static_cast<uint8_t *>(calloc(blocks, HDF_BLOCK)), *r = img, *p = img + HDF_BLOCK, *env = p + 128;
    char err[200];

    REQUIRE(img != NULL);
    memcpy(r, "RDSK", 4);
    wr(r + 4, 64);
    wr(r + 16, 512);
    wr(r + 24, 0xFFFFFFFF);
    wr(r + 28, 1);
    wr(r + 32, 0xFFFFFFFF);
    sum(r, 64, 8);
    memcpy(p, "PART", 4);
    wr(p + 4, 64);
    wr(p + 16, 0xFFFFFFFF);
    p[36] = 3;
    memcpy(p + 37, "DH0", 3);
    wr(env, 16);
    wr(env + 4, 128);
    wr(env + 12, 1);            /* surfaces */
    wr(env + 16, 1);            /* sectors per block */
    wr(env + 20, 4);            /* blocks per track */
    wr(env + 24, 2);            /* reserved */
    wr(env + 36, 2);            /* low cylinder */
    wr(env + 40, (uint32_t)cyls - 1);
    wr(env + 64, dostype);
    sum(p, 64, 8);
    CHECK(hdf_format(img + 8 * HDF_BLOCK, (blocks - 8) * HDF_BLOCK, dostype, "WB", 1, err,
                     sizeof err) == 0);
    *size = blocks * HDF_BLOCK;
    return img;
}

TEST_CASE("hdf: rdb", "[hdf]")
{
    size_t size;
    uint8_t *img = rdb_image(&size, DOS(1)), *got = NULL;
    struct hdf h;
    char err[200];
    size_t len;

    REQUIRE(hdf_open(&h, img, size, err, sizeof err) == 0);
    CHECK(h.rdb && !strcmp(h.partname, "DH0") && h.offset == 8 * HDF_BLOCK
          && h.nblocks == 152 && h.root == 76);
    CHECK(hdf_write(&h, "File", "contents", 8, err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    hdf_close(&h);
    /* the partition alone is a raw image with the same file */
    REQUIRE(hdf_open(&h, img + 8 * HDF_BLOCK, 152 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(!h.rdb && hdf_read(&h, "file", &got, &len, err, sizeof err) == 0 && len == 8
          && !memcmp(got, "contents", 8));
    free(got);
    hdf_close(&h);
    /* broken: the RDSK checksum, a second partition, too short an image */
    img[100] ^= 1;
    CHECK(hdf_open(&h, img, size, err, sizeof err) == -1 && strstr(err, "RDSK"));
    img[100] ^= 1;
    wr(img + HDF_BLOCK + 16, 2);
    sum(img + HDF_BLOCK, 64, 8);
    CHECK(hdf_open(&h, img, size, err, sizeof err) == -1 && strstr(err, "more than one"));
    wr(img + HDF_BLOCK + 16, 0xFFFFFFFF);
    sum(img + HDF_BLOCK, 64, 8);
    CHECK(hdf_open(&h, img, size - 4 * HDF_BLOCK, err, sizeof err) == -1
          && strstr(err, "ends after"));
    free(img);
    /* the boot block must agree with the partition's DOS type */
    img = rdb_image(&size, DOS(3));
    wr(img + 8 * HDF_BLOCK, DOS(1));
    CHECK(hdf_open(&h, img, size, err, sizeof err) == -1 && strstr(err, "boot block"));
    free(img);
}

/* images that are refused or found damaged */
TEST_CASE("hdf: broken", "[hdf]")
{
    uint8_t *img = formatted(100, DOS(1)), *got;
    struct hdf h;
    char err[200];
    uint32_t hdr, data;
    size_t len;

    /* no file system, dircache, wrong size */
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK - 1, err, sizeof err) == -1);
    wr(img, DOS(5));
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == -1 && strstr(err, "DOS\\5"));
    wr(img, 0x4B49434B);
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == -1
          && strstr(err, "no AmigaDOS"));
    wr(img, DOS(1));
    /* the root's checksum, the bitmap flag, a bitmap checksum */
    img[50 * HDF_BLOCK + 300] ^= 1;
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == -1 && strstr(err, "root"));
    img[50 * HDF_BLOCK + 300] ^= 1;
    wr(img + 50 * HDF_BLOCK + 312, 0);
    sum(img + 50 * HDF_BLOCK, 128, 20);
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == -1 && strstr(err, "not marked"));
    wr(img + 50 * HDF_BLOCK + 312, 0xFFFFFFFF);
    sum(img + 50 * HDF_BLOCK, 128, 20);
    img[51 * HDF_BLOCK + 100] ^= 1;
    CHECK(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == -1 && strstr(err, "bitmap"));
    img[51 * HDF_BLOCK + 100] ^= 1;
    /* the check: a used block marked free, an allocated block unused */
    REQUIRE(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_write(&h, "F", "x", 1, err, sizeof err) == 0);
    hdr = 52;
    data = rd(img + hdr * HDF_BLOCK + 16);
    CHECK(data == 53);
    img[51 * HDF_BLOCK + 4 + (data - 2) / 32 * 4 + 3 - (data - 2) % 32 / 8] ^= (uint8_t)(1u << ((data - 2) % 8));
    sum(img + 51 * HDF_BLOCK, 128, 0);
    CHECK(hdf_check(&h, err, sizeof err) == -1 && strstr(err, "used but free"));
    img[51 * HDF_BLOCK + 4 + (data - 2) / 32 * 4 + 3 - (data - 2) % 32 / 8] ^= (uint8_t)(1u << ((data - 2) % 8));
    sum(img + 51 * HDF_BLOCK, 128, 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    img[51 * HDF_BLOCK + 4 + (90 - 2) / 32 * 4 + 3 - (90 - 2) % 32 / 8] ^= (uint8_t)(1u << ((90 - 2) % 8));
    sum(img + 51 * HDF_BLOCK, 128, 0);
    CHECK(hdf_check(&h, err, sizeof err) == -1 && strstr(err, "allocated but not used"));
    img[51 * HDF_BLOCK + 4 + (90 - 2) / 32 * 4 + 3 - (90 - 2) % 32 / 8] ^= (uint8_t)(1u << ((90 - 2) % 8));
    sum(img + 51 * HDF_BLOCK, 128, 0);
    /* a header with a wrong checksum, a size that does not fit the table */
    img[hdr * HDF_BLOCK + 200] ^= 1;
    CHECK(hdf_read(&h, "F", &got, &len, err, sizeof err) == -1 && strstr(err, "no valid header"));
    CHECK(hdf_check(&h, err, sizeof err) == -1);
    img[hdr * HDF_BLOCK + 200] ^= 1;
    wr(img + hdr * HDF_BLOCK + 324, 600);
    sum(img + hdr * HDF_BLOCK, 128, 20);
    CHECK(hdf_read(&h, "F", &got, &len, err, sizeof err) == -1 && strstr(err, "does not fit"));
    hdf_close(&h);
    free(img);
    /* OFS: a damaged data block */
    img = formatted(100, DOS(0));
    REQUIRE(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_write(&h, "F", "abc", 3, err, sizeof err) == 0);
    CHECK(reads(&h, "F", (const uint8_t *)"abc", 3));
    img[53 * HDF_BLOCK + 25] ^= 1;
    CHECK(hdf_read(&h, "F", &got, &len, err, sizeof err) == -1 && strstr(err, "damaged"));
    CHECK(hdf_check(&h, err, sizeof err) == -1 && strstr(err, "damaged"));
    hdf_close(&h);
    free(img);
}

TEST_CASE("hdf: hexfiles", "[hdf]")
{
    struct hdf h;
    char err[200];
    uint8_t *img = static_cast<uint8_t *>(calloc(64, HDF_BLOCK)), *back;
    size_t len;

    REQUIRE(img != NULL);
    CHECK(hdf_format(img, 64 * HDF_BLOCK, DOS(3), "Hex", 0, err, sizeof err) == 0);
    REQUIRE(hdf_open(&h, img, 64 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_write_hex(&h, "Bin", "00ff7F80aBcD", err, sizeof err) == 0);
    REQUIRE(hdf_read(&h, "Bin", &back, &len, err, sizeof err) == 0);
    CHECK(len == 6 && !memcmp(back, "\x00\xff\x7f\x80\xab\xcd", 6));
    free(back);
    CHECK(hdf_write_hex(&h, "Empty", "", err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    /* broken input: nothing is written */
    CHECK(hdf_write_hex(&h, "Odd", "abc", err, sizeof err) == -1 && strstr(err, "odd"));
    CHECK(hdf_write_hex(&h, "Bad", "0g", err, sizeof err) == -1 && strstr(err, "bad digit"));
    CHECK(hdf_write_hex(&h, "Bad", "0 ", err, sizeof err) == -1 && strstr(err, "bad digit"));
    CHECK(hdf_read(&h, "Odd", &back, &len, err, sizeof err) == -1);
    CHECK(hdf_read(&h, "Bad", &back, &len, err, sizeof err) == -1);
    hdf_close(&h);
    free(img);
}

TEST_CASE("hdf: listing", "[hdf]")
{
    uint8_t *img = formatted(100, DOS(3));
    struct hdf h;
    char err[200], out[200] = {};
    FILE *f = tmpfile();
    REQUIRE(f != NULL);

    REQUIRE(hdf_open(&h, img, 100 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_write(&h, "Readme", "hello", 5, err, sizeof err) == 0);
    CHECK(hdf_list(&h, "", f, err, sizeof err) == 0);
    CHECK(f && fseek(f, 0, SEEK_SET) == 0 && fread(out, 1, sizeof out - 1, f) == 9);
    fclose(f);
    CHECK(!strcmp(out, "Readme 5\n"));
    CHECK(hdf_list(&h, "Readme", stderr, err, sizeof err) == -1 && strstr(err, "not a directory"));
    hdf_close(&h);
    free(img);
}

TEST_CASE("hdf: files", "[hdf]")
{
    for (uint32_t t = 0; t < 4; t++)
        files(DOS(t));
}

TEST_CASE("hdf: format refused", "[hdf]")
{
    char err[200];
    uint8_t img[8 * HDF_BLOCK];

    CHECK(hdf_format(img, sizeof img, DOS(4), "x", 0, err, sizeof err) == -1);
    CHECK(hdf_format(img, sizeof img, DOS(1), "", 0, err, sizeof err) == -1);
}

/* a DD floppy (1760 blocks) as the release's disks are written: the
   layout of AmigaDOS's Format, a directory with a file in it */
static uint8_t *floppy(const uint8_t *a, size_t alen, const uint8_t *b, size_t blen)
{
    struct hdf h;
    char err[200];
    uint8_t *img = static_cast<uint8_t *>(malloc(1760 * HDF_BLOCK));

    REQUIRE(img != NULL);
    REQUIRE(hdf_format(img, 1760 * HDF_BLOCK, DOS(0), "BB2C", 17878, err, sizeof err) == 0);
    REQUIRE(hdf_open(&h, img, 1760 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_mkdir(&h, "userlibs", err, sizeof err) == 0);
    CHECK(hdf_write(&h, "userlibs/a", a, alen, err, sizeof err) == 0);
    CHECK(hdf_write(&h, "b", b, blen, err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    hdf_close(&h);
    return img;
}

TEST_CASE("hdf: floppy layout", "[hdf]")
{
    struct hdf h;
    char err[200], name[HDF_NAMEMAX + 2];
    uint8_t *img = formatted(1760, DOS(0));
    const uint8_t *r = img + 880 * HDF_BLOCK, *bm = img + 881 * HDF_BLOCK;

    /* as Format of Workbench 1.3 wrote it on an empty ADF in the emulator
       (design.md of first-release, "Findings"): DOS\0, root 880, hash
       table of 72, bitmap 881 and no extension, root and bitmap
       allocated, the 30 bits after the last block (1760, 1761 and the
       longs after it) allocated */
    CHECK(rd(img) == DOS(0));
    CHECK(rd(r) == 2);
    CHECK(rd(r + 12) == 72);
    CHECK(rd(r + 312) == 0xFFFFFFFFu);
    CHECK(rd(r + 316) == 881);
    CHECK(rd(r + 320) == 0);
    CHECK(rd(r + 416) == 0);
    CHECK(rd(r + 508) == 1);
    CHECK(rd(bm + 4 + 27 * 4) == 0xFFFF3FFFu);
    CHECK(rd(bm + 4 + 54 * 4) == 0x3FFFFFFFu);
    for (size_t i = 55; i < 127; i++)
        CHECK(rd(bm + 4 + i * 4) == 0);
    REQUIRE(hdf_open(&h, img, 1760 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(h.root == 880);
    CHECK(hdf_free_blocks(&h) == 1756);
    hdf_volume_name(&h, name);
    CHECK(!strcmp(name, "Test"));
    hdf_close(&h);
    free(img);
}

TEST_CASE("hdf: directories", "[hdf]")
{
    struct hdf h;
    char err[200], out[200] = { 0 };
    uint8_t *a = pattern(30000, 1), *b = pattern(489, 2), *img = floppy(a, 30000, b, 489), *d;
    FILE *f = tmpfile();
    uint32_t dirblk = 0;

    REQUIRE(hdf_open(&h, img, 1760 * HDF_BLOCK, err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    CHECK(reads(&h, "userlibs/a", a, 30000));
    CHECK(reads(&h, "USERLIBS/A", a, 30000));
    CHECK(reads(&h, "b", b, 489));
    /* the directory block as AmigaDOS 1.3's MakeDir writes it: T_HEADER,
       its own number, no hash table size, ST_USERDIR, the root as parent,
       the root's date */
    for (uint32_t i = 0; i < 72 && !dirblk; i++)
        for (uint32_t n = rd(img + 880 * HDF_BLOCK + 24 + i * 4); n; n = rd(img + n * HDF_BLOCK + 496))
            if (rd(img + n * HDF_BLOCK + 508) == 2)
                dirblk = n;
    REQUIRE(dirblk == 882);
    d = img + dirblk * HDF_BLOCK;
    CHECK(rd(d) == 2);
    CHECK(rd(d + 4) == dirblk);
    CHECK(rd(d + 12) == 0);
    CHECK(rd(d + 500) == 880);
    CHECK(rd(d + 420) == 17878);
    CHECK(!memcmp(d + 432, "\x08userlibs", 9));
    /* listed as a directory; the file in it listed there */
    REQUIRE(f != NULL);
    CHECK(hdf_list(&h, "userlibs", f, err, sizeof err) == 0);
    CHECK(fseek(f, 0, SEEK_SET) == 0);
    CHECK(fread(out, 1, sizeof out - 1, f) == 8);
    CHECK(!strcmp(out, "a 30000\n"));
    fclose(f);
    /* refused: it exists, its parent is missing, a file as parent, a
       file read as a directory */
    CHECK(hdf_mkdir(&h, "userlibs", err, sizeof err) == -1);
    CHECK(strstr(err, "exists"));
    CHECK(hdf_mkdir(&h, "x/y", err, sizeof err) == -1);
    CHECK(hdf_mkdir(&h, "b/y", err, sizeof err) == -1);
    {
        uint8_t *got;
        size_t len;

        CHECK(hdf_read(&h, "userlibs", &got, &len, err, sizeof err) == -1);
        CHECK(strstr(err, "not a file"));
    }
    /* a directory in a directory */
    CHECK(hdf_mkdir(&h, "userlibs/sub", err, sizeof err) == 0);
    CHECK(hdf_write(&h, "userlibs/sub/c", "c", 1, err, sizeof err) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    CHECK(reads(&h, "userlibs/sub/c", (const uint8_t *)"c", 1));
    hdf_close(&h);
    free(img);
    free(a);
    free(b);
}

TEST_CASE("hdf: the same inputs give the same image", "[hdf]")
{
    uint8_t *a = pattern(100000, 3), *b = pattern(5, 4);
    uint8_t *one = floppy(a, 100000, b, 5), *two = floppy(a, 100000, b, 5);

    CHECK(!memcmp(one, two, 1760 * HDF_BLOCK));
    free(one);
    free(two);
    free(a);
    free(b);
}

TEST_CASE("hdf: a full image", "[hdf]")
{
    struct hdf h;
    char err[200];
    uint8_t *img = formatted(1760, DOS(0)), *big = pattern(1756 * 488, 5);
    uint32_t want;

    REQUIRE(hdf_open(&h, img, 1760 * HDF_BLOCK, err, sizeof err) == 0);
    /* 1756 data blocks, 24 extension blocks and a header: 1781 blocks of
       1756 free, 25 missing */
    want = hdf_blocks_for(&h, 1756 * 488);
    CHECK(want == 1781);
    CHECK(hdf_write(&h, "big", big, 1756 * 488, err, sizeof err) == -1);
    CHECK(strstr(err, "25 blocks missing"));
    /* nothing taken: the image is unchanged and checks clean */
    CHECK(hdf_free_blocks(&h) == 1756);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    /* what fits: 1756 blocks in all; one more byte does not */
    CHECK(hdf_write(&h, "fits", big, 1731 * 488, err, sizeof err) == 0);
    CHECK(hdf_free_blocks(&h) == 0);
    CHECK(hdf_check(&h, err, sizeof err) == 0);
    CHECK(hdf_mkdir(&h, "d", err, sizeof err) == -1);
    CHECK(strstr(err, "1 block missing"));
    hdf_close(&h);
    free(img);
    free(big);
}
