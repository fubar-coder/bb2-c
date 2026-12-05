/*
 * bytepatch - a file with a few bytes replaced at an offset, only where
 * the file holds the bytes the patch expects (tools/lib/bytepatch).
 *
 *   bytepatch IN OUT OFFSET EXPECT REPLACE
 *
 * Writes OUT only when the patch fits; exit status 1 on an error.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "cli.hpp"
extern "C" {
#include "bytepatch.h"
}

static int patch(const std::string &in, const std::string &out, const std::string &offset,
                 const std::string &expect, const std::string &replace)
{
    uint8_t *data = NULL, *exp = NULL, *rep = NULL;
    size_t size = 0, nexp = 0, nrep = 0, off;
    char err[200], *end;
    FILE *f;
    long n;
    int bad = 1;

    off = strtoul(offset.c_str(), &end, 0);
    if (offset.empty() || *end) {
        fprintf(stderr, "bytepatch: OFFSET %s is no number\n", offset.c_str());
        return 1;
    }
    if (bytepatch_hex(expect.c_str(), &exp, &nexp) || bytepatch_hex(replace.c_str(), &rep, &nrep)) {
        fprintf(stderr, "bytepatch: EXPECT and REPLACE are pairs of hexadecimal digits\n");
        goto done;
    }
    if (nexp != nrep) {
        fprintf(stderr, "bytepatch: EXPECT (%zu bytes) and REPLACE (%zu bytes) differ in length\n",
                nexp, nrep);
        goto done;
    }
    if (!(f = fopen(in.c_str(), "rb"))) {
        fprintf(stderr, "bytepatch: cannot read %s\n", in.c_str());
        goto done;
    }
    if (!fseek(f, 0, SEEK_END) && (n = ftell(f)) >= 0 && !fseek(f, 0, SEEK_SET)
        && (data = (uint8_t *)malloc((size_t)n + 1)) && fread(data, 1, (size_t)n, f) == (size_t)n)
        size = (size_t)n;
    else {
        fprintf(stderr, "bytepatch: cannot read %s\n", in.c_str());
        fclose(f);
        goto done;
    }
    fclose(f);
    if (bytepatch_apply(data, size, off, exp, rep, nexp, err, sizeof err)) {
        fprintf(stderr, "bytepatch: %s: %s\n", in.c_str(), err);
        goto done;
    }
    f = fopen(out.c_str(), "wb");
    if (!f || fwrite(data, 1, size, f) != size || fclose(f)) {
        fprintf(stderr, "bytepatch: cannot write %s\n", out.c_str());
        remove(out.c_str());
        goto done;
    }
    bad = 0;
done:
    free(data);
    free(exp);
    free(rep);
    return bad;
}

int main(int argc, char **argv)
{
    CLI::App app{"A file with bytes replaced at an offset, if the file holds the expected bytes.", "bytepatch"};
    std::string in, out, offset, expect, replace;
    int status = 0;

    app.add_option("IN", in, "the file to patch")->required();
    app.add_option("OUT", out, "the patched file, written only when the expected bytes are there")->required();
    app.add_option("OFFSET", offset, "where the patch starts (decimal, 0xHEX)")->required();
    app.add_option("EXPECT", expect, "the bytes that must be at OFFSET, as hexadecimal digits")->required();
    app.add_option("REPLACE", replace, "the bytes put there, as many as EXPECT")->required();
    app.footer("Exit status 0 patched, 1 IN cannot be read, the bytes at OFFSET are not EXPECT (OUT is "
               "not written), the arguments are no numbers or lengths differ, or OUT cannot be "
               "written, 2 usage error.");
    app.callback([&] { status = patch(in, out, offset, expect, replace); });
    return cli::run(app, argc, argv, status);
}
